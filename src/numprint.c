#include "consola.h"
#include "numprint.h"
#include "petscii_display.h"

void print_udec(unsigned long v) {
    char digits[11]; /* 32 bits sin signo caben en 10 digitos + margen */
    int i = 0;

    if (v == 0) {
        con_putchar('0');
        return;
    }
    while (v > 0 && i < (int)sizeof(digits)) {
        digits[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i > 0) {
        con_putchar(digits[--i]);
    }
}

void print_dec(long v) {
    if (v < 0) {
        con_putchar('-');
        /* Ojo: -LONG_MIN desborda un long con signo. No nos protegemos
         * de ese caso extremo aqui porque el lexer ya rechaza cualquier
         * entero que se acerque a MAXLONG con LEXERR_INT_OVERFLOW antes
         * de que llegue a guardarse en int_val. */
        print_udec((unsigned long)(-v));
    } else {
        print_udec((unsigned long)v);
    }
}

void print_float_approx(float v) {
    long ip;
    float frac;
    int i;

    if (v < 0.0f) {
        con_putchar('-');
        v = -v;
    }
    ip = (long)v;
    print_udec((unsigned long)ip);
    con_putchar('.');

    frac = v - (float)ip;
    for (i = 0; i < 6; i++) {
        int digit;
        frac *= 10.0f;
        digit = (int)frac;
        con_putchar((char)('0' + digit));
        frac -= (float)digit;
    }
}

/* Vive aqui y no en printer.c, con el resto de la impresion de numeros. */
/* Parte entera y 'decimales' cifras, redondeando (mitad hacia arriba). Si
 * 'mantisa' y el redondeo llega a 10, devuelve 1 sin escribir nada. v < 1e7. */
static unsigned char fijo(float v, unsigned char decimales, unsigned char mantisa) {
    long ip, f, tope, peso;
    unsigned char i;

    tope = 1;
    for (i = 0; i < decimales; i++) tope *= 10;
    ip = (long)v;
    f = (long)((v - (float)ip) * (float)tope + 0.5f);
    if (f >= tope) {
        f -= tope;
        ip++;
    }
    if (mantisa && ip >= 10) return 1;
    print_udec((unsigned long)ip);
    con_putchar('.');
    for (peso = tope / 10; peso > 0; peso /= 10) {
        con_putchar((char)('0' + (f / peso) % 10));
    }
    return 0;
}

/* Notacion exponencial a partir de 1e7 (un float de 32 bits no tiene mas
 * cifras fiables) y por debajo de 1e-4 (saldria 0.0000). */
void print_float_dec(float v, unsigned char decimales) {
    union { float f; unsigned long u; } bits;
    int e;

    bits.f = v;
    if ((bits.u & 0x7f800000UL) == 0x7f800000UL) {   /* sin esto, bucle sin fin */
        const char *s = (bits.u & 0x007fffffUL) ? "NAN"
                      : (bits.u & 0x80000000UL) ? "-INF" : "INF";
        fputs_ascii(s);
        return;
    }
    if (v < 0.0f) {
        con_putchar('-');
        v = -v;
    }
    if (v == 0.0f || (v >= 0.0001f && v < 10000000.0f)) {
        fijo(v, decimales, 0);
        return;
    }

    /* mantisa en [1, 10). Dividir de 10 en 10 pierde algo de precision en
     * los extremos, muy por debajo de la cuarta cifra decimal. */
    e = 0;
    while (v >= 10.0f) { v /= 10.0f; e++; }
    while (v < 1.0f)   { v *= 10.0f; e--; }
    if (fijo(v, decimales, 1)) {     /* 9.99999 redondea a 10: subir el exponente */
        e++;
        fijo(1.0f, decimales, 0);
    }
    con_putchar(ascii_a_petscii_pantalla('E'));   /* sin convertir saldria 'e' */
    print_dec((long)e);
}
