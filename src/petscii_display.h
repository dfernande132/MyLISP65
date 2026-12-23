#ifndef PETSCII_DISPLAY_H
#define PETSCII_DISPLAY_H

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

#include <stdio.h>

/* =========================================================================
 * Math65 - Traduccion ASCII -> pantalla (Hito 0)
 * =========================================================================
 * Sacado de main.c a un modulo aparte porque heap_test.c tambien
 * necesita mostrar en pantalla texto real de tiempo de ejecucion (nombres
 * de simbolo, contenido de strings recuperados del heap) -- exactamente
 * el mismo caso que tok->text en main.c.
 *
 * ascii_a_petscii_pantalla() es la operacion INVERSA de
 * petscii_input_to_ascii() (que sigue en main.c, es especifica del
 * REPL/teclado): traduce un byte ASCII real a lo que hay que escribir
 * con putchar() para que la fuente "shifted" del MEGA65 lo dibuje como
 * el caracter correcto. Ver decisiones.md, seccion 3.11, para la
 * medicion original que la confirmo.
 *
 * Solo usa constantes NUMERICAS (97, 122, 65, 90, 128, 32), no literales
 * de caracter ('a', 'z'...) -- por eso da igual compilar este fichero
 * con o sin --string-literals=shifted-petscii, el flag no tiene nada que
 * traducir aqui. Se agrupa con SIN el flag por coherencia con el resto
 * de modulos de mecanismo (lexer.c, heap.c, numprint.c).
 * ========================================================================= */

char ascii_a_petscii_pantalla(char c);

/* fputs(), pero traduciendo cada byte con ascii_a_petscii_pantalla()
 * antes de mostrarlo -- para cadenas ASCII reales en tiempo de
 * ejecucion, nunca para literales de codigo fuente (esos ya llevan el
 * flag del compilador en el fichero que los declara). */
void fputs_ascii(const char *s, FILE *out);

/* -------------------------------------------------------------------------
 * AÑADIDO EN MyLISP65 -- no existe en petscii_display.h de Math65, donde
 * esta funcion vive como `static` dentro de main.c.
 *
 * Se saca aqui porque los ARNESES de prueba tambien la necesitan: sin
 * ella, mylisp65_heap_test.prg y mylisp65_parser_test.prg arrancan con
 * el banco de fuente de mayusculas+graficos, y todo lo que impriman con
 * fputs_ascii() sale con las mayusculas y minusculas cambiadas.
 * Detectado por Dani al probar la Etapa 2 (ver decisiones 3.5): era un
 * fallo real de los arneses, no del lexer.
 *
 * Este es su sitio natural: petscii_display es "como se dibuja texto
 * ASCII en esta pantalla", y elegir el banco de fuente es exactamente
 * eso -- la otra mitad de lo que hace ascii_a_petscii_pantalla(). El
 * fichero se compila SIN el flag PETSCII y esta funcion solo usa
 * constantes numericas, asi que encaja sin condiciones.
 * ------------------------------------------------------------------- */
void mega65_set_lowercase_charset(void);

#endif
