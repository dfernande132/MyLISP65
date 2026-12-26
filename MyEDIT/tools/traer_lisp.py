"""Copia a src/lisp/ el codigo de lectura del interprete, para que el corrector
lea igual que LOAD.

    python tools/traer_lisp.py [carpeta]              copia
    python tools/traer_lisp.py --comprobar [carpeta]  avisa si han divergido

carpeta: fuentes del interprete (por omision ../MyLISP64/port64).
Unico cambio al copiar: se quita SValRealRange, el valor de los numeros con
decimales, que arrastra 2,2 KB de coma flotante y el corrector no usa. En C64 y
MEGA65 era void; ahora es int y devuelve -1 si el numero no cabe: eso lo dice
RealNoCabe (../reales.c), sin calcular el valor.
"""
import os, re, sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(RAIZ, 'src', 'lisp')


def lee(p):
    return open(p, encoding='latin-1', newline='').read().replace('\r\n', '\n').rstrip() + '\n'


def corta(s, ini, fin):
    if s.count(ini) != 1 or fin not in s:
        sys.exit('no encuentro: ' + ini)
    a = s.index(ini)
    return a, s.index(fin, a)


def genera(org):
    lex = lee(os.path.join(org, 'lexer.c'))
    tipo, valor = ('int', 'RealNoCabe(a, b)') if 'static int SValRealRange' in lex else ('void', '((void) 0)')
    a, b = corta(lex, 'static %s SValRealRange' % tipo, 'void NextToken(void) {')
    lex = lex[:a] + '#define SValRealRange(a, b, c) %s   /* MyEDIT: ver traer_lisp.py */\n\n' % valor + lex[b:]
    par = lee(os.path.join(org, 'parser.c'))
    a = corta(par, 'int ContarParentesis(', '{')[0]
    m = re.search(r'^\}', par[a:], re.M)
    par = '#include "parser.h"\n\n' + par[a:a + m.end()] + '\n'
    aviso = '/* COPIA del interprete: no editar aqui (tools/traer_lisp.py). */\n'
    return {'lexer.c': aviso + lex, 'lexer.h': aviso + lee(os.path.join(org, 'lexer.h')),
            'parentesis.c': aviso + par,
            'entrada_multilinea.c': aviso + lee(os.path.join(org, 'entrada_multilinea.c')),
            'entrada_multilinea.h': aviso + lee(os.path.join(org, 'entrada_multilinea.h'))}


def limites(org):
    """Los limites de src/lisp/heap_ops.h y parser.h (escritos a mano)."""
    r = {}
    for f, ns in (('heap_ops.h', ('SYMLEN', 'MAXSTRLEN')), ('parser.h', ('PROFUNDIDAD_MAXIMA',))):
        for n in ns:
            m = re.search(r'^#define\s+%s\s+(\d+)' % n, lee(os.path.join(org, f)), re.M)
            r[n] = m and m[1]
    return r


def main():
    args = sys.argv[1:]
    comprobar = '--comprobar' in args
    args = [a for a in args if a != '--comprobar']
    org = args[0] if args else os.path.join(RAIZ, '..', 'MyLISP64', 'port64')
    mal = 0
    for n, s in genera(org).items():
        p = os.path.join(DEST, n)
        if comprobar:
            if not os.path.exists(p) or lee(p) != s:
                print('DISTINTO', n); mal = 1
        else:
            open(p, 'w', encoding='latin-1', newline='\n').write(s)
    if limites(org) != limites(DEST):
        print('LIMITES', limites(org), limites(DEST)); mal = 1
    print('src/lisp:', 'DIVERGE' if mal else 'igual que el interprete')
    sys.exit(mal)


if __name__ == '__main__':
    main()
