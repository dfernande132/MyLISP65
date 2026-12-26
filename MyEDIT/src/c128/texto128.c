/* texto128.c - lo de texto.h con el texto en otro banco, que el programa no ve:
 * el 1 en C128 y el 5 en MEGA65. Se trae por trozos con banco.s o banco65.s.
 * 'mem' es una direccion de ese banco. */
#include <string.h>
#include "../texto.h"

#ifdef __CALYPSI__
typedef unsigned int dir_t;             /* una direccion, de cualquier banco */
#ifdef MAQ_MEGA65
extern char LINEA[256];
#else
#define LINEA ((const char *) 0x0b00)
#endif
#else                                   /* tests/pc/banco_pc.c */
typedef unsigned long dir_t;
#define __zpage
extern char LINEA[256];
#endif
extern __zpage dir_t za, zb, zn;
extern unsigned char b1_lee(void), b1_linea(void), b1_busca(void), b1_busca_atras(void);
extern void b1_mueve(void), b1_trae(void), b1_lleva(void);

static dir_t mem;
static pos_t cap, h0, h1;               /* hueco = [h0, h1) */

/* Copias del texto en el banco 0. 'copia' es para t_tramo() y t_hueco(); 'pag',
 * para t_lee(). *_n = 0: no vale. */
#define COPIA 1024
#define COPIA_MIN 512
static char copia[296 * 19];            /* un directorio de 1581 entero */
static pos_t copia_p, copia_n;
static unsigned char pag[256];
static pos_t pag_p, ultimo;
static unsigned int pag_n;

static void cambia(void) { copia_n = 0; pag_n = 0; }

void t_iniciar(char *memoria, pos_t capacidad) {
    mem = (dir_t) memoria;
    cap = capacidad;
    h0 = 0;
    h1 = capacidad;
    cambia();
}

pos_t t_libre(void) { return h1 - h0; }
pos_t t_largo(void) { return cap - (h1 - h0); }

/* n bytes desde la posicion p al banco 0; p + n <= t_largo() */
static void trae(char *d, pos_t p, unsigned int n) {
    unsigned int k;
    while (n) {
        k = n > 256 ? 256 : n;
        if (p < h0) {
            if (k > h0 - p) k = h0 - p;
            za = mem + p;
        } else {
            za = mem + p + (h1 - h0);
        }
        zb = (dir_t) d;
        zn = k;
        b1_trae();
        d += k;
        p += k;
        n -= k;
    }
}

/* Leer un byte suelto cuesta poco menos que traer dos. Cuando se leen seguidos,
 * hacia delante o hacia atras, se trae la pagina. */
unsigned char t_lee(pos_t p) {
    pos_t l;
    if (pag_n && p >= pag_p && p - pag_p < pag_n) return pag[p - pag_p];
    l = t_largo();
    if (p >= l) return 0;
    if (p == ultimo + 1 || p + 1 == ultimo) {
        pag_p = p & 0xff00u;
        pag_n = l - pag_p > 256 ? 256 : l - pag_p;
        trae((char *) pag, pag_p, pag_n);
        return pag[p - pag_p];
    }
    ultimo = p;
    za = mem + p;
    if (p >= h0) za += h1 - h0;
    return b1_lee();
}

static void hueco_a(pos_t p) {
    pos_t n;
    if (p < h0) {
        n = h0 - p;
        h0 = p;
        h1 -= n;
        za = mem + h0;
        zb = mem + h1;
        zn = n;
        b1_mueve();
    } else if (p > h0) {
        n = p - h0;
        za = mem + h1;
        zb = mem + h0;
        zn = n;
        b1_mueve();
        h0 = p;
        h1 += n;
    }
}

unsigned char t_mete(pos_t p, const char *s, unsigned int n) {
    unsigned int k;
    if (n > t_libre() || p > t_largo()) return 0;
    cambia();
    hueco_a(p);
    while (n) {
        k = n > 256 ? 256 : n;
        za = (dir_t) s;
        zb = mem + h0;
        zn = k;
        b1_lleva();
        h0 += k;
        s += k;
        n -= k;
    }
    return 1;
}

void t_quita(pos_t p, pos_t n) {
    pos_t l = t_largo();
    if (p >= l) return;
    if (n > l - p) n = l - p;
    cambia();
    hueco_a(p);
    h1 += n;
}

pos_t t_fin_linea(pos_t p) {
    if (p < h0) {
        za = mem + p;
        zn = h0 - p;
        if (b1_busca()) return (pos_t) (za - mem);
        p = h0;
    }
    if (p >= t_largo()) return t_largo();
    p += h1 - h0;
    za = mem + p;
    zn = cap - p;
    b1_busca();
    return (pos_t) (za - mem - (h1 - h0));
}

pos_t t_ini_linea(pos_t p) {
    if (p > t_largo()) p = t_largo();
    if (p > h0) {
        zn = p - h0;
        za = mem + p + (h1 - h0);
        if (b1_busca_atras()) return (pos_t) (za - mem - (h1 - h0));
        p = h0;
    }
    if (p == 0) return 0;
    za = mem + p;
    zn = p;
    b1_busca_atras();
    return (pos_t) (za - mem);
}

unsigned char t_copia(pos_t p, char *d, unsigned char max) {
    unsigned char n = 0, k, q;
    if (p < h0) {
        q = h0 - p > max ? max : (unsigned char) (h0 - p);
        if (q == 0) return 0;
        za = mem + p;
        zn = q;
        n = b1_linea();
        memcpy(d, LINEA, n);
        if (n < q || n == max) return n;
        p = h0;
    }
    if (p >= t_largo()) return n;
    k = max - n;
    if (k == 0) return n;
    p += h1 - h0;
    if (cap - p < k) k = (unsigned char) (cap - p);
    za = mem + p;
    zn = k;
    k = b1_linea();
    memcpy(d + n, LINEA, k);
    return n + k;
}

char *t_hueco(pos_t *n) {
    copia_n = 0;
    *n = sizeof copia;
    return copia;
}

const char *t_tramo(pos_t p, pos_t *n) {
    pos_t quedan = t_largo() - p;
    if (copia_n == 0 || p < copia_p || p - copia_p > copia_n || (copia_n - (p - copia_p) < COPIA_MIN && copia_n - (p - copia_p) < quedan)) {
        copia_p = p;
        copia_n = quedan > COPIA ? COPIA : quedan;
        trae(copia, p, copia_n);
    }
    *n = copia_n - (p - copia_p);
    return copia + (p - copia_p);
}
