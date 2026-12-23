/* NOTA (Fase 4 del roadmap 1.0, decisiones.md 3.11x): el flag
 * --string-literals=shifted-petscii YA NO EXISTE en el proyecto -- se
 * retiro de TODAS las unidades de compilacion. Los comentarios de mas
 * abajo que hablan de "CON el flag"/"SIN el flag" describen como estaba
 * repartido ANTES y se conservan como historia (explican la separacion
 * entre mecanismo y presentacion, que sigue vigente), pero su premisa
 * sobre los flags ya no vale: hoy TODOS los literales son ASCII real y
 * la traduccion ocurre en tiempo de ejecucion, en fputs_ascii()/
 * puts_ascii(). Ver la REGLA UNICA DE LITERALES del Makefile. */

#include "consola.h"
/* SIN --string-literals=shifted-petscii (ver Makefile) -- este fichero
 * no tiene ningun literal de texto, solo mecanismo de bajo nivel (una
 * direccion fija del KERNAL y una comparacion de caracter de control,
 * '\n', que el flag PETSCII no traduce -- solo traduce letras, ver
 * numprint.c/petscii_display.c para el mismo razonamiento). Mismo
 * criterio que lexer.c/heap.c/eval.c/diff.c: logica de mecanismo, no de
 * presentacion.
 *
 * CHROUT ($FFD2): rutina del KERNAL de los Commodore desde el PET/C64,
 * escribe UN byte en el canal de salida actual (la pantalla, aqui
 * siempre -- nunca se abre ningun canal aparte). Mismo estilo que usa
 * el propio MEGA65-SDK para llamar al KERNAL desde C (ver
 * contrib/MEGA65-SDK/src/stub_write.c) y que ya usa input.c para GETIN
 * ($FFE4) -- puntero a funcion a direccion fija, sin ensamblado en
 * linea. */
#define KERNAL_CHROUT ( (void (*)(char)) 0xffd2 )

void con_putchar(char c) {
    if (c == '\n') {
        c = '\r'; /* el KERNAL usa CR para bajar de linea, no LF -- ver
                   * consola.h y la 3.114 para la verificacion contra
                   * stub_write.c real. */
    }
    KERNAL_CHROUT(c);
}
