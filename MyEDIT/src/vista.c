#include <string.h>
#include "edit.h"
#include "formato.h"
#include "mensajes.h"
#include "plat.h"
#include "vista.h"

#define ANCHO_MAX 80
char v_nombre[NOMBRE_MAX + 1];
char v_aviso[40];
static char lin[ANCHO_MAX + 1];
static unsigned char est[ANCHO_MAX];

/* ---- colores ----------------------------------------------------------- */

/* Estados: 0 entre palabras, 1 en un simbolo, 2 numero, '"' cadena, ';'. Como
 * en el interprete, cadenas y comentarios acaban con la linea. */
void v_colorea(const char *s, unsigned char *estilo, unsigned char n, unsigned char *estado) {
    unsigned char e = *estado, c, r;
    for (; n != 0; n--) {
        c = (unsigned char) *s++;
        if (e == ';') {
            r = E_COMENTARIO;
        } else if (e == '"') {
            r = E_CADENA;
            if (c == '"') e = 0;
        } else if (c == ';') {
            e = c;
            r = E_COMENTARIO;
        } else if (c == '"') {
            e = c;
            r = E_CADENA;
        } else if (c == '(' || c == ')' || c == '\'') {
            e = 0;
            r = E_PARENTESIS;
        } else if (c == ' ') {
            e = 0;
            r = E_TEXTO;
        } else {
            if (e == 0) {
                e = 1;
                /* un '-' es numero solo si le sigue una cifra */
                if ((c >= '0' && c <= '9') || (c == '-' && n > 1 && *s >= '0' && *s <= '9')) e = 2;
            }
            r = e == 2 ? E_NUMERO : E_TEXTO;
        }
        *estilo++ = r;
    }
    *estado = e;
}

/* ---- texto ------------------------------------------------------------- */

static void fila(unsigned char f, pos_t p) {
    unsigned char estado = 0, n;
    unsigned int salta = ed_izq;

    while (salta) {             /* lo que queda a la izquierda de la ventana */
        n = salta > ANCHO_MAX ? ANCHO_MAX : (unsigned char) salta;
        if (t_copia(p, lin, n) < n) {
            pl_fila(f + 1, lin, est, 0);
            return;
        }
        v_colorea(lin, est, n, &estado);
        p += n;
        salta -= n;
    }
    n = t_copia(p, lin, ed_ancho);
    v_colorea(lin, est, n, &estado);
    pl_fila(f + 1, lin, est, n);
}

static void filas(unsigned char f, unsigned char hasta) {
    unsigned char i;
    pos_t p = ed_vpos;
    for (i = 0; i < f && p <= t_largo(); i++) p = t_fin_linea(p) + 1;
    for (i = f; i < hasta; i++) {
        /* tras la ultima linea p queda en t_largo()+1 */
        if (p <= t_largo()) {
            fila(i, p);
            p = t_fin_linea(p) + 1;
        } else {
            pl_fila(i + 1, lin, est, 0);
        }
    }
}

/* ---- barra de estado --------------------------------------------------- */

char *v_numero(char *d, unsigned int v) {
    char b[5];
    unsigned char i = 0;
    do {
        b[i++] = (char) ('0' + v % 10);
        v /= 10;
    } while (v);
    while (i) *d++ = b[--i];
    return d;
}

/* nombre* .......... linea:columna. El nombre y la marca solo se pintan si
 * han cambiado: la barra sale en cada tecla. */
#define ANCHO_LC 12
static unsigned char marca;         /* la que hay en pantalla; 0 = ninguna */

static void barra(void) {
    char *p;
    unsigned char m = ed_cambiado ? '*' : ' ';
    memset(lin, ' ', ANCHO_LC);
    if (m != marca) {
        marca = m;
        memset(lin, ' ', pl_ancho);
        p = lin + 1;
        strcpy(p, v_nombre[0] ? v_nombre : MSG_SIN_NOMBRE);
        p += strlen(p);
        *p++ = (char) m;
        *p = ' ';
        lin[pl_ancho - ANCHO_LC] = '\0';
        pl_texto(0, 0, lin, E_BARRA);
        memset(lin, ' ', ANCHO_LC);
    }
    p = v_numero(lin, ed_lin + 1);
    *p++ = ':';
    v_numero(p, ed_col() + 1);
    lin[ANCHO_LC] = '\0';
    pl_texto(0, pl_ancho - ANCHO_LC, lin, E_BARRA);
}

/* ---- */

void v_iniciar(void) {
    ed_ancho = pl_ancho;
    ed_alto = pl_filas - 2;
}

static void cursor(void) {
    pl_cursor((unsigned char) (ed_lin - ed_vlin) + 1, (unsigned char) (ed_col() - ed_izq));
}

void v_pinta(void) {
    unsigned char f, q = ed_ajusta(&f);
    switch (q) {
    case PINTA_SUBE:
        pl_sube(1);
        if (f) filas(ed_alto - 2, ed_alto - 1);
        fila(ed_alto - 1, ed_ini);
        break;
    case PINTA_BAJA:
        pl_baja(1);
        fila(0, ed_ini);
        break;
    case PINTA_LINEA:
        if (f == (unsigned char) (ed_lin - ed_vlin)) fila(f, ed_ini);
        else filas(f, f + 1);
        break;
    case PINTA_METE:
        if (f + 1 < ed_alto) pl_baja(f + 2);
        filas(f, f + 2 > ed_alto ? ed_alto : f + 2);
        break;
    case PINTA_QUITA:
        if (f + 1 < ed_alto) pl_sube(f + 2);
        filas(f, f + 1);
        filas(ed_alto - 1, ed_alto);
        break;
    case PINTA_DESDE:
    case PINTA_TODO:
        filas(f, ed_alto);
        break;
    }
    barra();
    cursor();
}

void v_barra(void) {
    marca = 0;
    barra();
}

void v_repinta(void) {
    unsigned char f;
    ed_ajusta(&f);
    filas(0, ed_alto);
    v_barra();
    v_mensaje("", E_MENSAJE);
    cursor();
}

/* ---- fila de mensajes -------------------------------------------------- */

void v_mensaje(const char *s, unsigned char estilo) {
    if (*s == '\0') s = MSG_AYUDA_CORTA;
    pl_fila(pl_filas - 1, lin, est, 0);
    pl_texto(pl_filas - 1, 0, s, estilo);
}

unsigned char v_pide(const char *que, char *s, unsigned char max) {
    unsigned char n = 0, c, x0 = (unsigned char) strlen(que);
    char t[2];

    v_mensaje(que, E_MENSAJE);
    t[1] = '\0';
    for (;;) {
        pl_cursor(pl_filas - 1, x0 + n);
        c = pl_tecla();
        if (c == T_RETURN) {
            s[n] = '\0';
            c = 1;
            break;
        }
        if (c == T_ORDEN || c == T_ESC || c == T_STOP) {
            c = 0;
            break;
        }
        if (c == T_DEL) {
            if (n) {
                n--;
                pl_texto(pl_filas - 1, x0 + n, " ", E_MENSAJE);
            }
            continue;
        }
        c = fm_tecla(c);
        if (c && n < max && x0 + n < pl_ancho - 1) {
            s[n++] = (char) c;
            t[0] = (char) c;
            pl_texto(pl_filas - 1, x0 + n - 1, t, E_TEXTO);
        }
    }
    v_mensaje("", E_MENSAJE);
    cursor();
    return c;
}

unsigned char v_confirma(const char *que) {
    unsigned char c;
    v_mensaje(que, E_ERROR);
    pl_cursor(pl_filas - 1, (unsigned char) strlen(que));
    c = fm_tecla(pl_tecla()) | 0x20;
    v_mensaje("", E_MENSAJE);
    cursor();
    return c == MSG_LETRA_SI;
}

static unsigned char x_cuenta;

void v_progreso(const char *que, const char *nombre) {
    unsigned char x = (unsigned char) strlen(que);
    v_mensaje(que, E_MENSAJE);
    pl_texto(pl_filas - 1, x, nombre, E_TEXTO);
    x_cuenta = x + (unsigned char) strlen(nombre) + 1;
}

void v_cuenta(unsigned int n) {
    *v_numero(lin, n) = '\0';
    pl_texto(pl_filas - 1, x_cuenta, lin, E_NUMERO);
}

static void entrada(const char *e, unsigned char f, unsigned char elegida) {
    memset(lin, ' ', NOMBRE_MAX + 8);
    memcpy(lin + 1, e, strlen(e));
    *v_numero(lin + NOMBRE_MAX + 3, (unsigned char) e[V_ENTRADA - 2] | (unsigned int) (unsigned char) e[V_ENTRADA - 1] << 8) = ' ';
    lin[NOMBRE_MAX + 8] = '\0';
    pl_texto(f + 1, 0, lin, elegida ? E_BARRA : E_TEXTO);
}

unsigned int v_elige(const char *lista, unsigned int n, const char *pie) {
    unsigned int sel = 0, pag = V_NINGUNA, i;
    unsigned char f, c;

    v_mensaje(pie, E_MENSAJE);
    for (;;) {
        if (pag == V_NINGUNA || sel < pag || sel - pag >= ed_alto) {
            pag = sel - sel % ed_alto;
            for (f = 0; f < ed_alto; f++) {
                pl_fila(f + 1, lin, est, 0);
                if (pag + f < n) entrada(lista + (pag + f) * V_ENTRADA, f, 0);
            }
        }
        f = (unsigned char) (sel - pag);
        entrada(lista + sel * V_ENTRADA, f, 1);
        pl_cursor(f + 1, 0);
        c = pl_tecla();
        entrada(lista + sel * V_ENTRADA, f, 0);
        i = sel;
        switch (c) {
        case T_ARRIBA: if (i) i--; break;
        case T_ABAJO: i++; break;
        case T_F2: case T_IZQUIERDA: i = i < ed_alto ? 0 : i - ed_alto; break;
        case T_F4: case T_DERECHA: i += ed_alto; break;
        case T_HOME: i = 0; break;
        case T_RETURN: return sel;
        case T_ORDEN: case T_ESC: case T_STOP: return V_NINGUNA;
        }
        sel = i < n ? i : n - 1;
    }
}

void v_ayuda(void) {
    const char *p = MSG_AYUDA;
    unsigned char f, n;
    for (f = 1; f < pl_filas - 1; f++) {
        for (n = 0; *p && *p != '\n'; n++) lin[n] = *p++;
        if (*p) p++;
        lin[n] = '\0';
        pl_fila(f, lin, est, 0);
        pl_texto(f, 0, lin, f == 1 ? E_NUMERO : E_TEXTO);
    }
    v_mensaje(MSG_PULSA_TECLA, E_MENSAJE);
    pl_cursor(pl_filas - 1, (unsigned char) strlen(MSG_PULSA_TECLA));
    pl_tecla();
    v_repinta();
}
