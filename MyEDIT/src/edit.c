#include <string.h>
#include "edit.h"
#include "plat.h"
#include "revisa.h"

pos_t ed_pos, ed_ini, ed_vpos;
unsigned int ed_lin, ed_lineas, ed_vlin, ed_izq;
unsigned char ed_cambiado;
unsigned int ed_version;
unsigned char ed_alto = 23, ed_ancho = 40;

static unsigned int meta;           /* columna que se intenta mantener */
static unsigned char pinta;
static unsigned int pinta_lin;      /* linea de PINTA_LINEA y PINTA_DESDE */

static unsigned int clip_n;
static unsigned char clip_seguido;  /* la orden anterior fue cortar o copiar */

/* Se llama con ed_ini todavia en la linea 'lin'. Puede haber varias ordenes
 * entre dos ed_ajusta(): lo pendiente se junta con lo nuevo. */
static void toca(unsigned char que, unsigned int lin) {
    ed_version++;
    if (lin < ed_vlin) {                /* cambia algo por encima de la ventana */
        ed_vlin = lin;
        ed_vpos = ed_ini;
        que = PINTA_TODO;
    }
    if (pinta != PINTA_NADA && (lin != pinta_lin || que != PINTA_LINEA || pinta != PINTA_LINEA)) {
        if (que < PINTA_DESDE) que = PINTA_DESDE;       /* METE y QUITA no se suman */
        if (pinta_lin < lin) lin = pinta_lin;
    }
    if (que > pinta) pinta = que;
    pinta_lin = lin;
}

/* Tras mover el cursor dentro de lo que ya esta contado. */
static void movido(void) {
    meta = ed_col();
    clip_seguido = 0;
}

static void al_principio(void) {
    ed_pos = ed_ini = ed_vpos = 0;
    ed_lin = ed_vlin = ed_izq = 0;
    ed_version++;
    movido();
    pinta = PINTA_TODO;
}

static unsigned int cuenta_lf(pos_t a, pos_t b) {
    unsigned int n = 0;
    while ((a = t_fin_linea(a)) < b) {
        n++;
        a++;
    }
    return n;
}

unsigned int ed_linea_de(pos_t p) { return ed_lin - cuenta_lf(p, ed_pos); }

void ed_nuevo(void) {
    t_quita(0, t_largo());
    ed_lineas = 1;
    ed_cambiado = 0;
    al_principio();
}

void ed_cargado(void) {
    ed_lineas = cuenta_lf(0, t_largo()) + 1;
    ed_cambiado = 0;
    al_principio();
}

unsigned char ed_ajusta(unsigned char *fila) {
    unsigned char r = pinta, dos = 0;
    unsigned int c = ed_col();
    pos_t p;

    /* cambios por debajo de la ventana: no se ven */
    if (r != PINTA_TODO && r != PINTA_NADA && pinta_lin - ed_vlin >= ed_alto)
        r = PINTA_NADA;
    if (ed_lin < ed_vlin) {
        r = (r == PINTA_NADA && ed_vlin - ed_lin == 1) ? PINTA_BAJA : PINTA_TODO;
        ed_vlin = ed_lin;
        ed_vpos = ed_ini;
    } else if (ed_lin - ed_vlin >= ed_alto) {
        /* una linea nueva al final de la ventana: sube todo y se pintan dos */
        dos = r == PINTA_METE && pinta_lin + 1 == ed_lin;
        r = ((r == PINTA_NADA || dos) && ed_lin - ed_vlin == ed_alto) ? PINTA_SUBE : PINTA_TODO;
        if (ed_lin - ed_vlin == ed_alto) {      /* una fila: lo habitual */
            ed_vlin++;
            ed_vpos = t_fin_linea(ed_vpos) + 1;
        } else {
            p = ed_ini;
            for (ed_vlin = ed_lin; ed_lin - ed_vlin < (unsigned int) ed_alto - 1; ed_vlin--)
                p = t_ini_linea(p - 1);
            ed_vpos = p;
        }
    }
    /* a los lados se salta media pantalla: repintar todo por columna no va */
    if (c < ed_izq || c - ed_izq >= ed_ancho) {
        ed_izq = c < ed_ancho ? 0 : c - (ed_ancho >> 1);
        r = PINTA_TODO;
    }
    *fila = dos;
    if (r >= PINTA_LINEA && r <= PINTA_DESDE)
        *fila = (unsigned char) (pinta_lin - ed_vlin);
    pinta = PINTA_NADA;
    return r;
}

/* ---- escribir ---------------------------------------------------------- */

unsigned char ed_mete(char c) {
    if (!t_mete(ed_pos, &c, 1)) return 0;
    ed_cambiado = 1;
    ed_pos++;
    if (c == 10) {
        toca(PINTA_METE, ed_lin);
        ed_lin++;
        ed_lineas++;
        ed_ini = ed_pos;
    } else {
        toca(PINTA_LINEA, ed_lin);
    }
    movido();
    return 1;
}

void ed_borra_der(void) {
    unsigned char c;
    clip_seguido = 0;
    if (ed_pos >= t_largo()) return;
    c = t_lee(ed_pos);
    t_quita(ed_pos, 1);
    ed_cambiado = 1;
    if (c == 10) {
        ed_lineas--;
        toca(PINTA_QUITA, ed_lin);
    } else {
        toca(PINTA_LINEA, ed_lin);
    }
}

void ed_borra_izq(void) {
    if (ed_pos == 0) return;
    ed_izquierda();
    ed_borra_der();
}

/* ---- moverse ----------------------------------------------------------- */

void ed_va(pos_t p) {
    if (p > t_largo()) p = t_largo();
    if (p >= ed_pos) ed_lin += cuenta_lf(ed_pos, p);
    else ed_lin -= cuenta_lf(p, ed_pos);
    ed_pos = p;
    ed_ini = t_ini_linea(p);
    movido();
}

void ed_izquierda(void) {
    if (ed_pos != 0) {
        if (ed_pos == ed_ini) {
            ed_lin--;
            ed_ini = t_ini_linea(ed_pos - 1);
        }
        ed_pos--;
    }
    movido();
}

void ed_derecha(void) {
    if (ed_pos < t_largo()) {
        if (t_lee(ed_pos++) == 10) {
            ed_lin++;
            ed_ini = ed_pos;
        }
    }
    movido();
}

/* A la columna meta de la linea que empieza en ed_ini. */
static void a_la_meta(void) {
    pos_t f = t_fin_linea(ed_ini);
    ed_pos = ((unsigned int) (f - ed_ini) > meta) ? ed_ini + meta : f;
    clip_seguido = 0;
}

void ed_arriba(void) {
    if (ed_lin == 0) return;
    ed_lin--;
    ed_ini = t_ini_linea(ed_ini - 1);
    a_la_meta();
}

void ed_abajo(void) {
    if (ed_lin + 1 >= ed_lineas) return;
    ed_lin++;
    ed_ini = t_fin_linea(ed_pos) + 1;
    a_la_meta();
}

void ed_pagina_arriba(void) {
    unsigned char i;
    for (i = 1; i < ed_alto; i++) ed_arriba();
}

void ed_pagina_abajo(void) {
    unsigned char i;
    for (i = 1; i < ed_alto; i++) ed_abajo();
}

void ed_inicio_linea(void) {
    ed_pos = ed_ini;
    movido();
}

void ed_fin_linea(void) {
    ed_pos = t_fin_linea(ed_pos);
    movido();
}

void ed_inicio(void) {
    ed_pos = ed_ini = 0;
    ed_lin = 0;
    movido();
}

void ed_fin(void) {
    ed_pos = t_largo();
    ed_ini = t_ini_linea(ed_pos);
    ed_lin = ed_lineas - 1;
    movido();
}

void ed_va_linea(unsigned int n) {
    if (n >= ed_lineas) n = ed_lineas - 1;
    if (n < ed_lin && n < ed_lin - n) ed_inicio();
    while (ed_lin < n) {
        ed_ini = t_fin_linea(ed_ini) + 1;
        ed_lin++;
    }
    while (ed_lin > n) {
        ed_ini = t_ini_linea(ed_ini - 1);
        ed_lin--;
    }
    ed_inicio_linea();
}

/* ---- lineas enteras ---------------------------------------------------- */

static unsigned char al_clip(void) {
    pos_t n = t_fin_linea(ed_pos) - ed_ini;
    pos_t p = ed_ini;
    if (!clip_seguido) clip_n = 0;
    if (n >= pl_clip_max - clip_n) return 0;
    while (n--) pl_clip_pon(clip_n++, (char) t_lee(p++));
    pl_clip_pon(clip_n++, 10);
    return 1;
}

unsigned char ed_corta(void) {
    pos_t f = t_fin_linea(ed_pos);
    if (ed_ini == t_largo()) return 1;      /* ultima linea, vacia */
    if (!al_clip()) return 0;
    if (f < t_largo()) {
        f++;
        ed_lineas--;
    }
    t_quita(ed_ini, f - ed_ini);
    ed_pos = ed_ini;
    ed_cambiado = 1;
    toca(PINTA_QUITA, ed_lin);
    movido();
    clip_seguido = 1;
    return 1;
}

unsigned char ed_copia(void) {
    if (!al_clip()) return 0;
    ed_inicio_linea();
    ed_abajo();
    clip_seguido = 1;
    return 1;
}

unsigned char ed_pega(void) {
    char b[64];
    unsigned int i;
    unsigned char k, n;

    if (clip_n == 0) return 1;
    if (clip_n > t_libre()) return 0;
    toca(PINTA_DESDE, ed_lin);
    for (i = 0; i < clip_n; i += n) {
        n = clip_n - i > sizeof b ? sizeof b : (unsigned char) (clip_n - i);
        pl_clip_saca(b, i, n);
        t_mete(ed_ini + i, b, n);
        for (k = 0; k < n; k++)
            if (b[k] == 10) {
                ed_lin++;
                ed_lineas++;
            }
    }
    ed_pos = ed_ini = ed_ini + clip_n;
    ed_cambiado = 1;
    movido();
    return 1;
}

/* ---- buscar ------------------------------------------------------------ */

static unsigned char mayus(unsigned char c) {
    return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

unsigned char ed_busca(const char *s) {
    pos_t l = t_largo(), n, p, q;
    const char *t;
    unsigned char c, c0 = mayus((unsigned char) *s);

    if (c0 == 0) return 0;
    p = ed_pos;
    for (n = l; n != 0; n--) {
        if (++p >= l) p = 0;
        if (mayus(t_lee(p)) != c0) continue;
        q = p;
        t = s;
        do {
            c = mayus((unsigned char) *++t);
            q++;
        } while (c != 0 && mayus(t_lee(q)) == c);
        if (c == 0) {
            ed_va(p);
            return 1;
        }
    }
    return 0;
}

/* ---- parentesis -------------------------------------------------------- */

pos_t ed_ini_expresion(pos_t p) {
    p = t_ini_linea(p);
    while (p != 0 && t_lee(p) != '(') p = t_ini_linea(p - 1);
    return p;
}

/* Parentesis abiertos entre el comienzo de la expresion y 'hasta'. Cadenas y
 * comentarios acaban en el fin de linea, como al contar en el interprete. */
#define PILA_MAX 64
#define pila ((pos_t *) rv_union)   /* prestado, como en disco.c */
static unsigned char pila_n;
static unsigned char dentro;        /* '"' o ';' si 'hasta' cae ahi */

static void paso(unsigned char c) {
    if (c == 10) dentro = 0;
    else if (dentro == ';') return;
    else if (c == '"') dentro ^= '"';
    else if (dentro == 0 && c == ';') dentro = ';';
}

static void abiertos(pos_t hasta) {
    pos_t p = ed_ini_expresion(hasta);
    unsigned char c;
    pila_n = 0;
    dentro = 0;
    for (; p < hasta; p++) {
        c = t_lee(p);
        paso(c);
        if (dentro) continue;
        if (c == '(') {
            if (pila_n < PILA_MAX) pila[pila_n++] = p;
        } else if (c == ')' && pila_n) {
            pila_n--;
        }
    }
}

unsigned char ed_pareja(void) {
    pos_t p = ed_pos;
    unsigned char c = t_lee(p);
    unsigned int n = 0;

    if (c != '(' && c != ')') {
        if (p == 0) return 0;
        c = t_lee(--p);
        if (c != '(' && c != ')') return 0;
    }
    abiertos(p);
    if (dentro) return 0;
    if (c == ')') {
        if (pila_n == 0) return 0;
        ed_va(pila[pila_n - 1]);
        return 1;
    }
    for (; (c = t_lee(p)) != 0; p++) {
        paso(c);
        if (dentro) continue;
        if (c == '(') n++;
        else if (c == ')' && --n == 0) {
            ed_va(p);
            return 1;
        }
    }
    return 0;
}

/* Salto de linea. La nueva empieza dos columnas a la derecha del parentesis
 * abierto mas interior. En la columna 0 no se toca nada mas. */
unsigned char ed_intro(void) {
    static const char blancos[] = "                                ";
    unsigned int s = 0;
    pos_t p;

    if (ed_pos != ed_ini) {
        abiertos(ed_pos);
        if (pila_n) {
            p = pila[pila_n - 1];
            s = (unsigned int) (p - t_ini_linea(p)) + 2;
            if (s > sizeof blancos - 1) s = sizeof blancos - 1;
        }
        if (t_libre() <= s) return 0;
        while (t_lee(ed_pos) == ' ') t_quita(ed_pos, 1);
    }
    if (!ed_mete(10)) return 0;
    if (s) {
        t_mete(ed_pos, blancos, s);
        ed_pos += s;
        movido();
    }
    return 1;
}
