#ifndef HEAP_TEST_OPS_H
#define HEAP_TEST_OPS_H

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
 * MyLISP65 - Casos de prueba del heap CON literales reales (Etapa 1)
 * =========================================================================
 * Este fichero existe por el mismo motivo que commands.c (ver su
 * cabecera, y decisiones.md de Math65 3.4/3.8/3.19): heap_test.c se
 * compila CON --string-literals=shifted-petscii porque tiene que
 * mostrar texto en pantalla, y ese flag traduce CUALQUIER literal de
 * cadena o de caracter del fichero -- incluidos los que se usan como
 * DATO (internar el simbolo "X", crear el string "hola") o para
 * COMPARAR contra lo recuperado del heap.
 *
 * En Math65 ese error se cometio de verdad y costo una sesion: las
 * pruebas fallaban en Xemu real aunque el texto se viera bien en
 * pantalla. Aqui la creacion Y la comparacion viven en este fichero,
 * compilado SIN el flag, y heap_test.c solo llama y muestra.
 * ========================================================================= */

/* Interna "X" dos veces. Deja los dos indices de symtab en *i1 e *i2.
 * Devuelve 1 si son el MISMO indice (interning por nombre, ver
 * heap_ops.h -- en MyLISP el interning es a nivel de symtab, no de
 * celda: MakeSym() crea una celda nueva cada vez). */
int test_ops_intern_x(unsigned int *i1, unsigned int *i2);

/* Interna "CAR" y "CDR" y comprueba que salen indices DISTINTOS. */
int test_ops_intern_distintos(unsigned int *i_car, unsigned int *i_cdr);

/* Comprueba que el nombre guardado en symtab[symidx] es exactamente
 * "X". Copia lo recuperado en destino (para que heap_test.c lo pueda
 * mostrar con fputs_ascii()) y devuelve 1/0. */
int test_ops_nombre_es_x(unsigned int symidx, char *destino, unsigned int max);

/* Limite de SYMLEN (8 caracteres significativos, REFERENCIA_TECNICA_NEXT
 * seccion 2): "MIFUNCIONLARGA" y "MIFUNCIONCORTA" comparten los ocho
 * primeros caracteres, asi que TIENEN que internarse al mismo indice.
 * No es un bug, es comportamiento documentado del lenguaje -- se fija
 * aqui para que no cambie sin que nadie se entere. */
int test_ops_symlen_trunca(unsigned int *i1, unsigned int *i2);

/* Crea el string "hola", lo deja en *idx, copia el contenido recuperado
 * en destino y devuelve 1 si coincide caracter a caracter. */
int test_ops_string_hola(CellIdx *idx, char *destino, unsigned int max);

#endif
