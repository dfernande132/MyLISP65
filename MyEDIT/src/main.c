#include <string.h>
#include "corrige.h"
#include "disco.h"
#include "edit.h"
#include "formato.h"
#include "mensajes.h"
#include "plat.h"
#include "vista.h"

#ifdef __CALYPSI__
#pragma require __preserve_zp
#endif

#define BUSCA_MAX 24
static char busca[BUSCA_MAX + 1];
static unsigned char aviso;         /* hay un mensaje en pantalla: la tecla siguiente lo quita */

static void avisa(const char *s) {
    v_mensaje(s, E_ERROR);
    aviso = 1;
}

/* Acabada una orden de disco: su aviso, o el resultado, que ya esta puesto. */
static void disco(const char *s) {
    if (s) v_mensaje(s, E_ERROR);
    aviso = 1;
}

static void ir_a_linea(void) {
    char s[6];
    const char *p = s;
    unsigned int n = 0;
    if (!v_pide(MSG_LINEA, s, 5)) return;
    for (; *p >= '0' && *p <= '9'; p++) n = n > 6000 ? 60000U : n * 10 + (unsigned int) (*p - '0');
    if (n) ed_va_linea(n - 1);
}

static void buscar(void) {
    char s[BUSCA_MAX + 1];
    unsigned char i = 0;
    if (!v_pide(MSG_BUSCAR, s, BUSCA_MAX)) return;
    if (s[0]) do busca[i] = s[i]; while (s[i++]);
    if (busca[0] && !ed_busca(busca)) avisa(MSG_NO_ESTA);
}

/* Guarda si hace falta y sale de forma que BASIC cargue el interprete. */
static unsigned char lanzar;

static unsigned char a_lisp(void) {
    const char *q;

    if (ed_cambiado) {
        disco(d_guarda(0));
        if (ed_cambiado) return 0;      /* error o cancelado */
    }
    if (!d_existe(pl_lisp, &q)) {
        if (q[0] == '6' && q[1] == '2') {
            strcpy(v_aviso, pl_lisp);
            strcat(v_aviso, MSG_NO_LISP);
            q = v_aviso;
        }
        avisa(q);
        return 0;
    }
    return lanzar = 1;
}

static void corrige(const char *s) {
    if (s) avisa(s);
}

static unsigned char tecla(unsigned char c);

/* Letras que hacen lo mismo que una tecla. */
static const unsigned char igual[] = {
    'h', T_HOME, 'e', T_CLR, 'u', T_F2, 'd', T_F4, 'l', T_F3, 's', T_F5, 'c', T_F7
};

/* Devuelve 1 para salir. */
static unsigned char orden(void) {
    unsigned char c, i;

    v_mensaje(MSG_ORDEN, E_MENSAJE);
    c = pl_tecla();
    v_mensaje("", E_MENSAJE);
    if (c == T_ORDEN || c == T_ESC || c == T_STOP) return 0;
    c = fm_tecla(c);
    if (c >= 'A' && c <= 'Z') c += 32;
    for (i = 0; i < sizeof igual; i += 2)
        if (c == igual[i]) return tecla(igual[i + 1]);
    switch (c) {
    case 't': ed_inicio(); break;
    case 'b': ed_fin(); break;
    case 'k': if (!ed_corta()) avisa(MSG_CLIP_LLENO); break;
    case 'y': if (!ed_copia()) avisa(MSG_CLIP_LLENO); break;
    case 'p': if (!ed_pega()) avisa(MSG_LLENO); break;
    case 'm': if (!ed_pareja()) avisa(MSG_SIN_PAREJA); break;
    case 'g': ir_a_linea(); break;
    case 'f': buscar(); break;
    case 'n':
        if (!ed_cambiado || v_confirma(MSG_DESCARTAR)) {
            ed_nuevo();
            v_nombre[0] = '\0';
            v_repinta();
        }
        break;
    case 'q':
        return !ed_cambiado || v_confirma(MSG_DESCARTAR);
    case 'a': disco(d_guarda(1)); break;
    case 'x': corrige(c_expresion()); break;
    case 'r': return a_lisp();
    default: avisa(MSG_ORDEN_NO);
    }
    return 0;
}

static unsigned char tecla(unsigned char c) {
    unsigned char bien = 1;
    if (aviso) {
        aviso = 0;
        v_mensaje("", E_MENSAJE);
    }
    switch (c) {
    case T_ARRIBA: ed_arriba(); break;
    case T_ABAJO: ed_abajo(); break;
    case T_IZQUIERDA: ed_izquierda(); break;
    case T_DERECHA: ed_derecha(); break;
    case T_HOME: ed_inicio_linea(); break;
    case T_CLR: ed_fin_linea(); break;
    case T_F2: ed_pagina_arriba(); break;
    case T_F4: ed_pagina_abajo(); break;
    case T_DEL: ed_borra_izq(); break;
    case T_INST: ed_borra_der(); break;
    case T_RETURN: bien = ed_intro(); break;
    case T_MRETURN: bien = ed_mete(10); break;
    case T_F1: v_ayuda(); break;
    case T_F3: disco(d_carga()); break;
    case T_F5: disco(d_guarda(0)); break;
    case T_F7: corrige(c_todo()); break;
    case T_F8: corrige(c_siguiente()); break;
    case T_ORDEN: case T_ESC: return orden();
    default:
        c = fm_tecla(c);
        if (c) bien = ed_mete((char) c);
    }
    if (!bien) avisa(MSG_LLENO);
    return 0;
}

int main(void) {
    pl_iniciar();
    t_iniciar(pl_memoria(), pl_memoria_bytes());
    ed_nuevo();
    v_iniciar();
    v_repinta();
    for (;;) {
        /* con teclas esperando no se pinta: el cursor no se queda atras */
        if (tecla(pl_tecla())) break;
        if (!pl_hay_tecla()) v_pinta();
    }
    pl_terminar();
    if (lanzar) pl_lanza();
    pl_vuelve();
    return 0;
}
