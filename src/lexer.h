#ifndef LEXER_H
#define LEXER_H

/* NOTA (5 sep 2026): los comentarios de mas abajo que hablan de
 * "--string-literals=shifted-petscii", de "este fichero SI/NO lleva el
 * flag" o de separar literales por proposito describen un esquema que
 * YA NO SE USA. El flag se retiro de todo el proyecto: ahora TODOS los
 * literales son ASCII real y la traduccion a pantalla ocurre una sola
 * vez, en tiempo de ejecucion, en fputs_ascii(). El motivo y el bug que
 * lo provoco estan en decisiones_mylisp65.md 3.8/3.9. Se dejan esos
 * comentarios porque explican POR QUE cada fichero esta partido como
 * esta (la separacion entre datos y presentacion sigue siendo buena
 * idea), pero su premisa sobre los flags ya no vale. */

/* =========================================================================
 * MyLISP65 - Lexer (Etapa 2)
 * =========================================================================
 * Puerto de src/lexer.h de MyLISP_Next. Cambios respecto al original:
 * solo se quitan los __z88dk_fastcall (convencion de llamada de z88dk;
 * Calypsi ya pasa los argumentos por pseudo-registros de zero page, no
 * hay nada equivalente que pedir -- decisiones.md 1.4.1 de Math65).
 *
 * SYMLEN se define aqui Y en heap_ops.h con el mismo valor (8). Es una
 * redefinicion IDENTICA, que C permite sin avisar, y es como estaba en
 * el Next -- los dos modulos son independientes a proposito y ninguno
 * incluye al otro.
 *
 * lexer.c se compila SIN --string-literals=shifted-petscii, y eso NO es
 * negociable: clasifica bytes crudos de entrada comparandolos contra
 * 'A'/'Z'/'a'/'z'/'('/')'/'\''... Con el flag puesto esos literales
 * saldrian traducidos y el lexer dejaria de reconocer su propia
 * gramatica (decisiones.md 3.4 de Math65).
 * ========================================================================= */

/* SYMLEN y STRLEN vivian aqui duplicados: SYMLEN repetia el de
 * heap_ops.h, y STRLEN era MAXSTRLEN con otro nombre. Los dos se
 * retiraron el 6 sep 2026 (decisiones 7.12) -- tener el mismo limite en
 * dos sitios con valores que pueden divergir es una bomba de relojeria,
 * y con nombres distintos ademas es invisible al grep. Ahora vienen de
 * heap_ops.h, que es donde viven las tablas que dimensionan. */
#include "heap_ops.h"

#define MAXLEN  500   /* longitud maxima de linea de entrada y buffers */

typedef enum {
    TOK_LPAREN, TOK_RPAREN, TOK_QUOTE, TOK_SYMBOL,
    TOK_INT, TOK_RAT, TOK_FLOAT, TOK_EOF, TOK_ERROR,
    TOK_STRING
} TokenType;

/* --- estado del lexer, equivalente a las variables globales de Pascal --- */
extern char      Line[MAXLEN + 1];
extern int       Pos;              /* indice 1-based, igual que en Pascal */
extern TokenType LastType;
extern char      LastText[MAXSTRLEN + 1];
extern long      LastInt;
#ifndef MYLISP_SIN_FLOTANTES
extern float     LastFloat;
#endif
extern long      LastRatNum;
extern long      LastRatDen;

/* Fija Line, reinicia Pos=1 y cachea Len (strlen(Line)) una sola vez --
   sustituye al patron repetido "strcpy(Line,...); Pos=1;" que estaba
   duplicado en repl.c, load.c y los ficheros de test. CurChar() usa el
   Len cacheado en vez de recalcular strlen(Line) en cada llamada (antes
   se recalculaba decenas de veces por cada NextToken()). */
void SetLine(const char *texto);

void NextToken(void);

#endif