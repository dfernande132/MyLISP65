#include "lisp/lexer.h"

/* 0, o -1 si el real no cabe en un float. Sin calcular su valor: compara sus
 * cifras y su orden de magnitud con el tope de SValRealRange. */
int RealNoCabe(int i, int fin) {
    static const char tope[] = "340282288";
    static int orden, x;
    static unsigned char punto, n, mayor;
    static char c, neg;

    orden = x = 0;
    punto = n = mayor = 0;
    if (Line[i - 1] == '-') i++;
    for (; i < fin; i++) {
        c = Line[i - 1];
        if (c == '.') { punto = 1; continue; }
        if ((c < '0' || c > '9')) break;
        if (n == 0 && c == '0') {           /* ceros de delante */
            if (punto) orden--;
            continue;
        }
        if (!punto) orden++;
        if (n < 9) {
            if (mayor == 0 && c != tope[n]) mayor = c > tope[n] ? 1 : 2;
            n++;
        }
    }
    if (n == 0) return 0;
    if (n < 9 && mayor == 0) mayor = 2;
    if (i < fin) {                          /* la E */
        neg = Line[i++];
        if (neg == '+' || neg == '-') i++;
        for (; i < fin; i++) if (x < 1000) x = x * 10 + (Line[i - 1] - '0');
        orden += neg == '-' ? -x : x;
    }
    return orden > 39 || (orden == 39 && mayor == 1) ? -1 : 0;
}
