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
 * El porque del guard, con los numeros delante:
 *
 * ParseExpr() y ParseList() son mutuamente recursivas, y ParseList() se
 * llama a si misma UNA VEZ POR ELEMENTO de la lista (`rest =
 * ParseList()` despues de `first = ParseExpr()`). O sea que la
 * profundidad de recursion de C no depende solo del anidamiento de
 * parentesis: crece tambien con la LONGITUD de cada lista. En el Z80
 * eso era tolerable. En el 6502 la pila de HARDWARE son 256 bytes
 * fijos, sin guard y sin aviso: al desbordarse pisa direcciones de
 * retorno y el programa salta a memoria basura. Math65 se comio
 * exactamente ese cuelgue (decisiones.md 3.76/3.80: 14 niveles de
 * parentesis bien, 15 cuelgue, con 7 JSR por nivel ~= 105 JSR).
 *
 * MEDIDO sobre los nueve programas LISP reales del proyecto,
 * simulando EL CONTADOR TAL COMO ESTA ESCRITO (que cuenta los dos
 * puntos de recursion de ParseList mas la bajada de ParseExpr):
 *
 *     TicTacToe.lsp  33      CAS.lsp        31      DERIVA.lsp  28
 *     SORT.lsp       25      BASIC.lsp      24      ORDEN.lsp   23
 *     test.lsp       23      REGRESS.lsp    21      PCAS.lsp    17
 *
 * O sea que el objetivo del proyecto necesita 31 y el programa mas
 * exigente de la carpeta necesita 33. El primer valor que se puso (32)
 * habria roto CAS.LSP por un nivel -- el error se detecto al recalcular
 * la simulacion tras arreglar la colocacion del guard, no en Xemu.
 *
 * TECHO REAL, MEDIDO EN XEMU (Dani, 5 sep 2026, bloque 4 de la bateria):
 *
 *     anidado 40 (contador  80) -> sobrevive
 *     anidado 50 (contador 100) -> CUELGA
 *
 * Encaja con lo que midio Math65 para su propia gramatica (~105 JSR de
 * presupuesto antes de desbordar la pila hardware, decisiones.md
 * 3.76/3.81) -- dos parsers distintos, mismo techo de maquina, que es
 * justo lo que cabia esperar si el limite es la pagina 1 del 6502 y no
 * el codigo.
 *
 * De ahi sale el numero: el contador tiene que quedarse entre los 33
 * que exige la carga real y los 80 que aguanta la maquina.
 *
 *     33  <---- 55 ----> 80
 *     |          |        |
 *     lo que     tope     ultimo valor
 *     pide       elegido  que sobrevive
 *     TicTacToe
 *
 * 55 deja un 66% de margen por encima de lo que hace falta y un 31% por
 * debajo de lo que se sabe que aguanta. El margen inferior importa mas
 * de lo que parece: los 80 se midieron con el arnes llamando a
 * ParseExpr casi desde main(), y en la Etapa 6 quien llamara sera
 * load.c, con varios marcos mas ya apilados debajo.
 */

/* Valor por DEFECTO de ParserTope -- ver el razonamiento de arriba.
 * Volver a medirlo cuando el evaluador anada sus propios marcos. */
/* SE QUEDA EN 55. Bajado a 38 el 13 nov 2026 y REVERTIDO el mismo dia:
 * la razon para bajarlo era falsa.
 *
 * Lo que se creyo: que el "contador 80" de las entradas 3.6/3.10 estaba
 * en otra escala que este tope, y que por tanto 55 quedaba POR ENCIMA
 * del techo de la maquina (anidamiento 42) y el guard no saltaba nunca.
 *
 * Lo que dice la MEDICION (13 nov 2026): PDEEP.LSP, con 38 anidamientos,
 * hace saltar el guard con el tope en 38. Si el parser contara un nivel
 * por parentesis no habria saltado -> cuenta DOS. Luego "anidado 40
 * (contador 80)" esta en las MISMAS unidades que este tope, no en otra,
 * y la escala de la 3.10 era correcta:
 *
 *     31   33   55        80        84
 *     |    |    |         |         |
 *     CAS  TTT  tope      ultimo    cuelga
 *               (27 pares)que aguanta
 *
 * 55 queda un 31% por debajo de los 80 que sobreviven. Era un numero
 * bien puesto desde el principio.
 *
 * Coste real en cstack, medido con PDEEP: 308 bytes a profundidad 38, o
 * sea ~8 bytes por nivel. A 55 serian ~440 bytes. El limite del parser
 * NO es el cstack: es la pagina 1 del 6502, igual que decia la 3.6.
 *
 * SIGUE ABIERTO lo que ya senalaba la 3.10: estos 80 se midieron en la
 * Etapa 2, antes de que el evaluador anadiera sus propios marcos POR
 * DEBAJO. Un parser a 55 DENTRO de un eval profundo no esta medido
 * (es lo que pretende WORST.LSP). */
#define PROFUNDIDAD_MAXIMA 55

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
