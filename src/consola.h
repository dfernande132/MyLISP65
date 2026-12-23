#ifndef CONSOLA_H
#define CONSOLA_H

/* Math65 - Fase 2 del roadmap 1.0 (purga de stdio, Math65_roadmap_1.0.md
 * seccion 5, decisiones.md 3.114). Reemplaza putchar()/puts()/fputs()
 * de <stdio.h> por tres funciones equivalentes que hablan DIRECTAMENTE
 * con CHROUT (KERNAL, $FFD2) -- SIN pasar por FILE/streams en absoluto,
 * asi el enlazador no arrastra streamlist.o/lib_fputc.o/lib_puts.o/
 * lib_fputs.o/lib_libfflush.o/lib_rdflush.o/lib_wrflush.o/lib_fseek.o/
 * lib_fclose.o ni la capa de stubs de fichero KERNAL (stub_write/open/
 * lseek/close) -- mientras exista una sola referencia a stdout o a
 * __global_streams, esa cadena entera se queda en el binario aunque no
 * se use para nada mas que la pantalla (medido en el .lst real antes de
 * escribir esto: 2388 bytes exactos, misma cifra ya anotada en la
 * 3.107).
 *
 * Tecnica identica a la de input.c con GETIN ($FFE4) -- puntero a
 * funcion a direccion fija, llamado como funcion normal, sin ensamblado
 * en linea. Verificada contra la fuente REAL del propio MEGA65-SDK
 * (contrib/MEGA65-SDK/src/stub_write.c, el fichero que compila a
 * stub_write.o): asi es EXACTAMENTE como _Stub_write() llama a CHROUT
 * para fd 1/2 (consola) -- `((void(*)(char))0xffd2)(c)`, traduciendo
 * cada '\n' a '\r' ANTES de la llamada (el KERNAL de los Commodore usa
 * retorno de carro para bajar de linea, nunca salto de linea). Esta
 * traduccion es identica a la que _Stub_write() ya le hacia a CUALQUIER
 * byte escrito con putchar()/puts()/fputs() -- con_putchar() la
 * reproduce para que quitar stdio no cambie ni un pixel de lo que ya se
 * ve en pantalla. */

/* Sustituye a putchar(c) -- un solo byte, traduciendo '\n' -> '\r'. */
void con_putchar(char c);

/* con_fputs()/con_puts() RETIRADAS en la Fase 4 (decisiones.md 3.122).
 * Existieron desde la Fase 2 como sustitutas exactas de fputs(s, stdout)
 * y puts(s), y las llamaba inicio.c/main.c directamente. Al retirar el
 * flag --string-literals=shifted-petscii (3.118) toda la impresion de
 * texto pasa por fputs_ascii()/puts_ascii() (petscii_display.h), que
 * traducen en tiempo de ejecucion y escriben con con_putchar(): NADIE
 * volvio a llamarlas. Confirmado por dos vias antes de quitarlas -- el
 * fuente (ninguna llamada fuera de su propia definicion) y el
 * ln6502.lst real (con_puts sin ninguna linea "Referenced from", y
 * con_fputs referenciada UNICAMENTE desde con_puts). 49 bytes.
 *
 * Si algun dia hiciera falta escribir una cadena SIN traducir a
 * pantalla, se reconstruyen en tres lineas sobre con_putchar(); pero
 * hoy la forma canonica de imprimir en este proyecto es
 * fputs_ascii()/puts_ascii(), y dejarlas vivas describia mal como
 * funciona el programa. */

#endif
