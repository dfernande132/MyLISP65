#!/usr/bin/env python3
"""Lee y reconstruye imagenes .d81 (1581: 80 pistas x 40 sectores x 256 B).

Escrito para poder meter BANNER.INI y math65.prg en el disco sin
depender de c1541/cbmconvert, que no estan instalados. El formato se
verifico contra math65.d81 real ANTES de escribir nada: se decodifico
el BAM y se recorrieron las cadenas de los 9 ficheros, y la particion
de los 3200 sectores salio exacta (3014 libres + 186 usados, cero
solapes, cero sin clasificar, y los contadores por pista cuadrando con
sus bitmaps).

  leer(img)                -> (cabecera_cruda, [(nombre, tipo, datos)])
  construir(plantilla, fs) -> bytes de una imagen nueva

Se conserva de la plantilla el sector de cabecera (40/0) y los 16
primeros bytes de cada sector de BAM (version de DOS, ID de disco,
autoboot), que es lo que identifica al disco. Todo lo demas -- bitmaps
del BAM, directorio y datos -- se reconstruye.
"""

PISTAS, SECTORES, TAM = 80, 40, 256
TOTAL = PISTAS * SECTORES * TAM
DIR_PISTA = 40

def off(t, s):
    return ((t - 1) * SECTORES + s) * TAM

def leer(img):
    fs = []
    t, s = DIR_PISTA, 3
    while t:
        sec = img[off(t, s):off(t, s) + TAM]
        for k in range(0, TAM, 32):
            e = sec[k:k + 32]
            if e[2] == 0:
                continue
            nombre = bytes(e[5:21]).replace(b'\xa0', b'').decode('latin1')
            ct, cs = e[3], e[4]
            datos = b''
            while ct:
                sc = img[off(ct, cs):off(ct, cs) + TAM]
                datos += sc[2:TAM] if sc[0] else sc[2:2 + sc[1] - 1]
                ct, cs = sc[0], sc[1]
            fs.append((nombre, e[2], datos))
        t, s = sec[0], sec[1]
    return img[off(DIR_PISTA, 0):off(DIR_PISTA, 0) + TAM], fs

def construir(plantilla, fs):
    img = bytearray(TOTAL)
    # cabecera y cabeceras de BAM tal cual venian
    for s in (0, 1, 2):
        img[off(DIR_PISTA, s):off(DIR_PISTA, s) + TAM] = \
            plantilla[off(DIR_PISTA, s):off(DIR_PISTA, s) + TAM]

    libres = [(t, s) for t in range(1, PISTAS + 1) if t != DIR_PISTA
                     for s in range(SECTORES)]
    usados = set()

    def escribir(datos):
        """Reparte 'datos' en la cadena de sectores. Devuelve (t,s,bloques)."""
        trozos = [datos[i:i + 254] for i in range(0, len(datos), 254)] or [b'']
        cad = [libres.pop(0) for _ in trozos]
        for i, (t, s) in enumerate(cad):
            usados.add((t, s))
            p = off(t, s)
            if i + 1 < len(cad):
                img[p], img[p + 1] = cad[i + 1]
            else:
                img[p], img[p + 1] = 0, len(trozos[i]) + 1
            img[p + 2:p + 2 + len(trozos[i])] = trozos[i]
        return cad[0][0], cad[0][1], len(cad)

    # datos primero, para saber donde empieza cada fichero
    entradas = []
    for nombre, tipo, datos in fs:
        t, s, nb = escribir(datos)
        entradas.append((nombre, tipo, t, s, nb))

    # directorio: 8 entradas por sector, a partir de 40/3
    nsec = max(1, (len(entradas) + 7) // 8)
    dirsecs = [(DIR_PISTA, 3 + i) for i in range(nsec)]
    for t, s in dirsecs:
        usados.add((t, s))
    for i, (t, s) in enumerate(dirsecs):
        p = off(t, s)
        if i + 1 < len(dirsecs):
            img[p], img[p + 1] = dirsecs[i + 1]
        else:
            img[p], img[p + 1] = 0x00, 0xFF
        for k in range(8):
            n = i * 8 + k
            if n >= len(entradas):
                break
            nombre, tipo, ft, fsec, nb = entradas[n]
            e = p + k * 32
            img[e + 2] = tipo
            img[e + 3], img[e + 4] = ft, fsec
            img[e + 5:e + 21] = nombre.encode('latin1').ljust(16, b'\xa0')
            img[e + 30] = nb & 0xFF
            img[e + 31] = (nb >> 8) & 0xFF

    usados |= {(DIR_PISTA, 0), (DIR_PISTA, 1), (DIR_PISTA, 2)}

    # bitmaps del BAM: bit a 1 = libre
    for bamsec, t0 in ((1, 1), (2, 41)):
        p = off(DIR_PISTA, bamsec)
        for k in range(40):
            t = t0 + k
            bits = [0, 0, 0, 0, 0]
            n = 0
            for s in range(SECTORES):
                if (t, s) not in usados:
                    bits[s // 8] |= 1 << (s % 8)
                    n += 1
            e = p + 16 + k * 6
            img[e] = n
            img[e + 1:e + 6] = bytes(bits)
    return bytes(img)
