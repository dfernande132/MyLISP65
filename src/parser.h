#ifndef PARSER_H
#define PARSER_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP65 - Parser (Etapa 2)
 * =========================================================================
 * Puerto de src/parser.h/.c de MyLISP_Next. Dos cambios sobre el
 * original, uno trivial y uno que es la razon de ser de esta cabecera:
 *
 *   1. Fuera los __z88dk_fastcall, y printf() sustituido por fputs()
 *      (ver el criterio de la Etapa 0: nada de especificadores de
 *      formato en este proyecto).
 *
 *   2. GUARD DE PROFUNDIDAD -- pieza NUEVA, no existe en el Next.
 *
 * ParseList() recorre los elementos de una lista en un BUCLE (desde la
 * 1.5; hasta la 1.1 se llamaba a si misma una vez por elemento), asi que
 * la recursion de C depende SOLO del anidamiento. La pila de HARDWARE son
 * 256 bytes fijos, sin guard y sin aviso: de ahi el contador.
 *
 * El contador sube 1 por cada '(', 1 por cada elemento mientras dura su
 * ParseExpr() y 1 por cada comilla: cada nivel de parentesis cuesta 2.
 *
 * TOPE 64 = 32 niveles, igual que en C64 (decision de Dani, 23 dic 2026).
 * Ultima medida del techo, con el parser recursivo (Etapa 2, decisiones
 * 3.6/3.10): contador 80 sobrevive, 84 cuelga. Con el bucle NO se ha
 * vuelto a medir el techo; PDEEP.LSP (32 niveles) comprueba que 64 cabe.
 * Sigue sin medir un parser al tope DENTRO de un eval profundo.
 * ========================================================================= */

/* Valor por DEFECTO de ParserTope -- ver el razonamiento de arriba. */
#define PROFUNDIDAD_MAXIMA 64

/* El tope efectivo es una VARIABLE, no la constante. Cuesta dos bytes y
 * permite calibrar sin recompilar: el arnes de pruebas lo sube para
 * buscar el techo real de la pila hardware, y se podra volver a medir
 * mas adelante (cuando el evaluador anada sus propios marcos) sin tocar
 * el codigo. Math65 tuvo que recompilar en cada iteracion de esa misma
 * medida (3.79/3.81/3.82). */
extern int ParserTope;

/* simbolos especiales, interned una vez por parser_init() */
extern unsigned int SYM_QUOTE;

/* Ademas de internar QUOTE, pone el contador de profundidad a cero --
 * hay que llamarla antes de cada expresion nueva, no solo al arrancar,
 * porque una expresion abortada a medias (por error lexico) puede
 * dejar el contador sin cuadrar. */
void parser_init(void);
void parser_reset_pico(void);

/* ParseExpr consume el token actual (LastType/LastText/...) y construye
 * la celda correspondiente, dejando el lexer posicionado en el token
 * siguiente al terminar -- igual que en MYLISP.pas. Debe llamarse
 * NextToken() una vez antes de la primera llamada. */
CellIdx ParseExpr(void);

/* ParseList consume tokens hasta encontrar TOK_RPAREN o TOK_EOF,
 * construyendo la lista de pares correspondiente. Asume que el LPAREN
 * inicial ya fue consumido por el llamante. */
CellIdx ParseList(void);

/* cuenta '(' menos ')' en una linea, ignorando lo que haya dentro de
 * strings y comentarios -- usado tanto por el REPL como por LOAD para
 * saber cuando una expresion multilinea esta completa */
int ContarParentesis(const char *s);

/* Diagnostico: profundidad maxima alcanzada desde el ultimo
 * parser_init(). No existe en el Next -- se anade para poder CALIBRAR
 * PROFUNDIDAD_MAXIMA con datos en vez de a ojo, que es justo el fallo
 * de proceso que Math65 documenta en su 3.81/3.82. */
extern int ParserProfundidadMaxima;

/* Pico de la SESION entera: no lo resetea parser_init(). Es el que sirve
 * para calibrar PROFUNDIDAD_MAXIMA con datos, y el que muestra (STATUS).
 * Solo vuelve a cero con (NEW). */
extern int ParserPicoSesion;

#endif
