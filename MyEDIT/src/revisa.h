#ifndef REVISA_H
#define REVISA_H
#include "texto.h"
/* Corrector: lee el texto como lo lee LOAD (mismo lexer y misma union de
 * lineas, en lisp/) y repite el recorrido del parser sin crear celdas.
 *
 *     rv_empezar(0, 0, 0);
 *     while (rv_siguiente()) ... rv_codigo, rv_pos, rv_lin ...
 *
 * Usa los buferes del lexer; el texto no debe cambiar entre llamadas. */
enum {
    RV_NADA,
    /* errores: LOAD no evalua la expresion */
    RV_FALTA_PAR,       /* se acaba el texto sin cerrar la expresion */
    RV_CADENA,          /* comillas sin cerrar en una linea */
    RV_SOBRA,           /* texto tras la expresion: rv_dato */
    RV_LEXICO,          /* LEX ERR: rv_dato */
    RV_PROFUNDA,        /* demasiado anidada */
    RV_EXPR_LARGA,      /* mas de 500 caracteres */
    RV_LINEA_LARGA,     /* linea que LOAD cortaria (mas de 499) */
    RV_PARADA,          /* rv_paso() pidio parar */
    /* avisos: LOAD la acepta, pero no como esta escrita */
    RV_AVISO,
    RV_CADENA_CORTADA = RV_AVISO,   /* mas de 63 caracteres */
    RV_SIMBOLO_CORTADO,             /* mas de 15 */
    RV_QUOTE_SOLO                   /* ' sin nada detras: LOAD pone NIL */
};

extern unsigned char rv_codigo;
extern pos_t rv_pos;                /* donde poner el cursor */
extern unsigned int rv_lin;         /* linea de rv_pos, desde 0 */
extern unsigned int rv_pista;       /* linea+1 donde quiza falta el ')', o 0 */
extern const char *rv_dato;         /* texto del token, o "" */
extern unsigned int rv_leidas;      /* lineas leidas, para el progreso */

/* La pone quien usa el corrector: se llama en cada linea leida. Si devuelve
 * algo distinto de 0, se deja de revisar (RV_PARADA). */
unsigned char rv_paso(void);

/* p debe ser principio de linea; lin, su numero. una != 0: solo la primera
 * expresion que haya desde ahi. */
void rv_empezar(pos_t p, unsigned int lin, unsigned char una);
unsigned char rv_siguiente(void);   /* 0 cuando no queda nada que decir */

/* La expresion que se esta uniendo. Solo se usa mientras se revisa: el resto del
 * tiempo es un bufer de paso para disco.c y edit.c. */
extern char rv_union[501];
#endif
