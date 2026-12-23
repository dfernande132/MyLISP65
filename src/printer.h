#ifndef PRINTER_H
#define PRINTER_H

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
 * MyLISP65 - Impresion de expresiones (Etapa 2)
 * =========================================================================
 * Puerto de src/printer.h/.c de MyLISP_Next. Tres cambios:
 *
 *   1. Fuera el __z88dk_fastcall.
 *
 *   2. Fuera printf(). Los flotantes salen por print_float_dec(v, 4)
 *      -- CUATRO decimales, exactamente los mismos que el printf("%.4f")
 *      del original, porque la salida de CAS.LSP se va a comparar contra
 *      la del Next. Ver el comentario de print_float_dec en numprint.h.
 *
 *   3. GUARD DE PROFUNDIDAD, pieza nueva, mismo motivo que en parser.h:
 *      PrintExpr() se llama a si misma sobre el CAR de cada par. Ojo al
 *      detalle: sobre el CDR NO recursa, avanza en un bucle -- asi que
 *      una lista de 500 elementos cuesta UN nivel, no 500. Lo que sube
 *      la profundidad es el ANIDAMIENTO, y en los programas reales del
 *      proyecto el maximo medido es 9 (CAS.lsp y TicTacToe.lsp). El
 *      guard esta para lo que el evaluador pueda construir en tiempo de
 *      ejecucion, que no tiene por que parecerse a lo que se escribio.
 *
 * Se compila CON --string-literals=shifted-petscii: es capa de
 * presentacion, igual que infix.c en Math65. Cuidado con la distincion
 * de siempre -- sus literales propios ("NIL", "(", ...) van por fputs()
 * porque ya vienen traducidos; los nombres de simbolo y el contenido de
 * los strings salen del heap en ASCII de tiempo de ejecucion y van por
 * fputs_ascii().
 * ========================================================================= */

/* Mismo valor que PROFUNDIDAD_MAXIMA del parser, pero constante propia:
 * son dos recursiones distintas, sobre estructuras distintas, y no hay
 * ningun motivo para que compartan tope si un dia hay que calibrarlas
 * por separado. */
#define PROFUNDIDAD_MAXIMA_PRINT 32

void PrintExpr(CellIdx idx);

/* Diagnostico, para calibrar igual que en el parser. */
extern int PrinterProfundidadMaxima;

#endif
