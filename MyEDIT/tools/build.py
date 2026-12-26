"""Compila MyEDIT con Calypsi 5.18 (cc6502, as6502 y ln6502 en el PATH).

    python tools/build.py c64|c128|mega65 [en|es]     deja dist/myedit64.prg, 128 o 65
"""
import os, re, subprocess, sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(RAIZ, 'src')
COMUN = ['main.c', 'vista.c', 'edit.c', 'formato.c', 'disco.c', 'corrige.c', 'revisa.c', 'reales.c',
         'lisp/lexer.c', 'lisp/parentesis.c', 'lisp/entrada_multilinea.c']
# port: destino de Calypsi, fuentes propias, mapa de memoria, PRG y opciones
PORTS = {
    'c64': ('c64', ['texto.c', 'cbm/disco_cbm.c', 'c64/plat_c64.c', 'c64/pantalla.s', 'c64/memoria.s', 'c64/clip.s'],
            'c64/c64-myedit.scm', 'myedit64.prg', []),
    # C128: la biblioteca de C64 sirve; pantalla.s de C64, para 40 columnas
    'c128': ('c64', ['c128/texto128.c', 'cbm/disco_cbm.c', 'c128/plat_c128.c', 'c64/pantalla.s', 'c128/banco.s', 'c128/vdc.s',
                     'c128/arranque.s'],
             'c128/c128-myedit.scm', 'myedit128.prg',
             ['-D', 'MAQ_C128', '-D', 'pl_fila=v40_fila', '-D', 'pl_sube=v40_sube', '-D', 'pl_baja=v40_baja']),
    'mega65': ('mega65', ['c128/texto128.c', 'cbm/disco_cbm.c', 'mega65/plat_m65.c', 'mega65/banco65.s', 'mega65/pantalla65.s',
                          'mega65/arranque65.s'],
               'mega65/mega65-myedit.scm', 'myedit65.prg', ['-D', 'MAQ_MEGA65']),
}


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else 'c64'
    idioma = sys.argv[2] if len(sys.argv) > 2 else 'en'
    target, propios, scm, prg, opciones = PORTS[port]
    obj = os.path.join(RAIZ, 'tools', 'obj', port + '_' + idioma)
    os.makedirs(obj, exist_ok=True)
    os.makedirs(os.path.join(RAIZ, 'dist'), exist_ok=True)
    objetos = []
    for f in COMUN + ['mensajes_%s.c' % idioma] + propios:
        o = os.path.join(obj, os.path.splitext(os.path.basename(f))[0] + '.o')
        if f.endswith('.c'):
            orden = ['cc6502', '--target=' + target, '-O2', '--force-switch', 'if-else', '-D', 'BUFFERS_ALTOS'] + (['-D', 'IDIOMA_ES'] if idioma == 'es' else []) + opciones[:2]
        else:
            orden = ['as6502', '--target=' + target] + (opciones if 'pantalla' in f else [])
        subprocess.check_call(orden + ['-o', o, os.path.join(SRC, f)], cwd=obj)
        objetos.append(o)
    salida = os.path.join(RAIZ, 'dist', prg if idioma == 'en' else prg.replace('.prg', '_es.prg'))
    subprocess.check_call(['ln6502', '--rtattr', 'exit=simplified', '--target=' + target, '-l',
                           '--output-format=prg', '-o', salida, os.path.join(SRC, scm)] + objetos, cwd=obj)
    if port == 'c128':                      # el SYS de C64 (2062), a $1C0E
        d = bytearray(open(salida, 'rb').read())
        if d[:2] != b'\x01\x08' or d[6:12] != b'\x9e 2062': sys.exit('cabecera inesperada')
        d[0:2] = b'\x01\x1c'
        d[6:12] = b'\x9e 7182'
        open(salida, 'wb').write(d)
    if port == 'mega65':                    # arranque65.s cuenta con esto
        r = re.search(r'^registers\s+0*2-0*(\w+)\s', open(os.path.join(obj, 'ln6502.lst')).read(), re.M)
        if not r or r[1] != '39': sys.exit('registers ya no acaba en $39: revisar arranque65.s')
    m = re.search(r'^program\s+\S+\s+(\S+)\s+(\S+)%', open(os.path.join(obj, 'ln6502.lst')).read(), re.M)
    print(salida, os.path.getsize(salida), 'bytes; memoria de programa ocupada al', m[2] + '%' if m else '?')


if __name__ == '__main__':
    main()
