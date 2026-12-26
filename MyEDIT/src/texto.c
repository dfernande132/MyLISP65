#include <string.h>
#include "texto.h"

static char *mem;
static pos_t cap, h0, h1;      /* hueco = [h0, h1) */

void t_iniciar(char *memoria, pos_t capacidad) {
    mem = memoria;
    cap = capacidad;
    h0 = 0;
    h1 = capacidad;
}

pos_t t_libre(void) { return h1 - h0; }
pos_t t_largo(void) { return cap - (h1 - h0); }

unsigned char t_lee(pos_t p) {
    if (p < h0) return (unsigned char) mem[p];
    p += h1 - h0;
    return p < cap ? (unsigned char) mem[p] : 0;
}

static void hueco_a(pos_t p) {
    pos_t n;
    if (p < h0) {
        n = h0 - p;
        h0 = p;
        h1 -= n;
        memmove(mem + h1, mem + h0, n);
    } else if (p > h0) {
        n = p - h0;
        memmove(mem + h0, mem + h1, n);
        h0 = p;
        h1 += n;
    }
}

unsigned char t_mete(pos_t p, const char *s, unsigned int n) {
    if (n > t_libre() || p > t_largo()) return 0;
    hueco_a(p);
    memcpy(mem + h0, s, n);
    h0 += n;
    return 1;
}

void t_quita(pos_t p, pos_t n) {
    pos_t l = t_largo();
    if (p >= l) return;
    if (n > l - p) n = l - p;
    hueco_a(p);
    h1 += n;
}

/* Las dos busquedas recorren cada trozo con un puntero: t_lee() por caracter
 * es varias veces mas lento en un 6502. */
pos_t t_fin_linea(pos_t p) {
    const char *q, *f;
    if (p < h0) {
        f = mem + h0;
        for (q = mem + p; q != f; q++)
            if (*q == 10) return (pos_t) (q - mem);
        p = h0;
    }
    p += h1 - h0;
    if (p >= cap) return t_largo();
    f = mem + cap;
    for (q = mem + p; q != f; q++)
        if (*q == 10) break;
    return (pos_t) (q - mem) - (h1 - h0);
}

pos_t t_ini_linea(pos_t p) {
    const char *q, *f;
    if (p > t_largo()) p = t_largo();
    if (p > h0) {
        f = mem + h1;
        for (q = f + (p - h0); q != f; q--)
            if (q[-1] == 10) return (pos_t) (q - mem) - (h1 - h0);
        p = h0;
    }
    for (q = mem + p; q != mem; q--)
        if (q[-1] == 10) break;
    return (pos_t) (q - mem);
}

unsigned char t_copia(pos_t p, char *d, unsigned char max) {
    const char *q, *f;
    unsigned char n = 0;
    char c;

    if (p < h0) {
        f = mem + h0;
        for (q = mem + p; q != f; q++) {
            c = *q;
            if (c == 10 || n == max) return n;
            d[n++] = c;
        }
        p = h0;
    }
    f = mem + cap;
    for (q = mem + (pos_t) (p + (h1 - h0)); q < f; q++) {
        c = *q;
        if (c == 10 || n == max) return n;
        d[n++] = c;
    }
    return n;
}

char *t_hueco(pos_t *n) {
    *n = h1 - h0;
    return mem + h0;
}

const char *t_tramo(pos_t p, pos_t *n) {
    if (p < h0) {
        *n = h0 - p;
        return mem + p;
    }
    p += h1 - h0;
    *n = p < cap ? cap - p : 0;
    return mem + p;
}
