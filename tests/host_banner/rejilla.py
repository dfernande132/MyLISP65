# -*- coding: utf-8 -*-
"""Reconstruye la rejilla 80x25 a partir del volcado de bytes de ./bt.
Muestra el layout y, debajo, un mapa con la TINTA de cada celda."""
import subprocess, sys

TINTAS = {144:'negro',5:'blanco',28:'rojo',159:'cian',156:'rosa',30:'verde',31:'azul',
          158:'amarillo',129:'naranja',149:'marron',150:'rojo_cla',151:'gris_osc',
          152:'gris_med',153:'verde_cl',154:'azul_cla',155:'gris_cla'}
CLAVE = {144:'k',5:'W',28:'r',159:'c',156:'p',30:'G',31:'b',158:'y',129:'o',149:'m',
         150:'R',151:'d',152:'M',153:'g',154:'B',155:'L'}

out = subprocess.run(['./bt'], capture_output=True, text=True).stdout.split('\n')
bytes_ = [int(x) for x in out[1].split()]

ANCHO, ALTO = 80, 25
tela  = [[' ']*ANCHO for _ in range(ALTO)]
tinta = [[' ']*ANCHO for _ in range(ALTO)]
f = c = 0
actual = 153      # el arranque real la fija enseguida
inverso = False
for b in bytes_:
    if b == 147:                      # CLR/HOME
        f = c = 0
    elif b == 10 or b == 13:          # salto de linea
        f += 1; c = 0
    elif b == 18:  inverso = True
    elif b == 146: inverso = False
    elif b in TINTAS:
        actual = b                    # cambio de tinta: NO consume celda
    else:
        if f < ALTO and c < ANCHO:
            # deshacer ascii_a_petscii_pantalla() para poder LEER el texto:
            #   minuscula 97-122 -> 65-90      mayuscula 65-90 -> 193-218
            if 193 <= b <= 218:   ch = chr(b - 128)          # era mayuscula
            elif 65 <= b <= 90:   ch = chr(b + 32)           # era minuscula
            elif 32 <= b < 127:   ch = chr(b)
            else:                 ch = '?'
            tela[f][c]  = ('#' if inverso and ch == ' ' else ch)
            tinta[f][c] = CLAVE.get(actual, '?') if tela[f][c] != ' ' else ' '
        c += 1

print("=== LAYOUT (# = celda maciza en video inverso) ===")
for i, fila in enumerate(tela[:16]):
    print("%2d|%s|" % (i, ''.join(fila).rstrip()))
print("\n=== TINTA POR CELDA ===")
for i, fila in enumerate(tinta[:16]):
    s = ''.join(fila).rstrip()
    if s: print("%2d|%s|" % (i, s))
print("\n=== tintas usadas por fila ===")
for i in range(16):
    usadas = sorted({t for t in tinta[i] if t != ' '})
    if usadas:
        nom = [n for k,n in TINTAS.items() if CLAVE[k] in usadas]
        print("  fila %2d: %s" % (i, ', '.join(sorted(nom))))
