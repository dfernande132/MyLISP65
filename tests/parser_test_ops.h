#ifndef PARSER_TEST_OPS_H
#define PARSER_TEST_OPS_H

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

#include "heap_ops.h"

/* =========================================================================
 * MyLISP65 - Casos de prueba del lexer/parser CON literales reales
 * =========================================================================
 * Mismo motivo que heap_test_ops.h y commands.h: parser_test.c se
 * compila CON --string-literals=shifted-petscii (imprime en pantalla), y
 * las expresiones de prueba ("(+ 1 2)", "'(1 2 3)", "3/4"...) son DATO
 * que se le pasa al lexer, no texto para mostrar. Si vivieran en el
 * fichero con el flag, el lexer recibiria bytes traducidos y no
 * reconoceria ni sus propios parentesis (decisiones.md 3.19 de Math65).
 * ========================================================================= */

/* --- bloque 1: lexer aislado ---
 * Cada funcion tokeniza una entrada concreta y comprueba tipos y
 * valores contra lo esperado, sin imprimir nada. Devuelve 1/0.
 * Los valores leidos se dejan en los punteros para que parser_test.c
 * los pueda mostrar aunque el caso falle -- ver un numero mal es mucho
 * mas util que ver "FALLO" a secas. */
int test_lex_enteros(long *v1, long *v2);          /* "42 -7"            */
int test_lex_racional(long *num, long *den);       /* "3/4"              */
int test_lex_flotante(float *v);                   /* "2.5"              */
int test_lex_simbolo(char *destino, unsigned int max);   /* "hola" -> HOLA */
int test_lex_simbolo_raro(char *destino, unsigned int max); /* "par?" */
int test_lex_string(char *destino, unsigned int max);    /* "\"Hola\"" tal cual */
int test_lex_operadores(void);      /* + * = / < > <= >= todos TOK_SYMBOL */
int test_lex_delimitadores(void);   /* ( ) ' reconocidos                  */
int test_lex_comentario(void);      /* "1 ; esto no cuenta" -> 1 y EOF    */
int test_lex_desbordamiento(void);  /* "99999999999" -> TOK_ERROR         */

/* --- bloque 2: parser + printer, ida y vuelta ---
 * Devuelve la entrada numero i (0..NUM_CASOS_PARSER-1) para que
 * parser_test.c la parsee e imprima. La comprobacion es VISUAL: la
 * salida esperada esta en parser_test.c, en el mismo orden. */
#define NUM_CASOS_PARSER 12
const char *test_entrada_parser(int i);

/* La salida esperada de cada caso. Vive en el fichero SIN flag junto a
 * la entrada -- ver el comentario de ESPERADAS[] en el .c. */
const char *test_esperado_parser(int i);

/* --- bloque 3: profundidad ---
 * Construye en un buffer propio N parentesis anidados alrededor de un 1
 * ("((((1))))") o una lista plana de N elementos ("(1 2 3 ...)"), y
 * devuelve el puntero. N como maximo 120; por encima devuelve NULL. */
const char *test_construir_anidado(int n);
const char *test_construir_lista(int n);

/* --- diagnostico (ver parser_test_ops.c) --- */
const char *test_esperado_simbolo(void);
const char *test_esperado_string(void);

#endif
