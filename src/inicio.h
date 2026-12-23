#ifndef INICIO_H
#define INICIO_H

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
 * MyLISP65 - Pantalla de inicio (Etapa 0)
 * =========================================================================
 * Equivalente a print_banner()/configurar_pantalla() de repl.c en
 * MyLISP_Next, y hermano de inicio.c de Math65. Se separa del REPL por
 * el mismo motivo que en Math65: es capa de presentacion pura y se
 * compila CON --string-literals=shifted-petscii, mientras que el REPL
 * necesita convivir con codigo que compara bytes crudos.
 *
 * Diferencia con el Next: alli configurar_pantalla() cambiaba a modo
 * tilemap 80x32 y cargaba font_8x8_bbc_system via console_ioctl(). Aqui
 * no hay nada de eso -- el MEGA65 ya arranca en modo texto de 80
 * columnas, y lo unico que hace falta es (a) seleccionar el banco de
 * fuente con minusculas (lo hace main.c con
 * mega65_set_lowercase_charset()) y (b) poner borde/fondo.
 *
 * TEMA (fijado por Dani sobre Xemu real, 5 sep 2026): tema OSCURO --
 * fondo Y borde en gris oscuro (indice 11), texto en verde claro/azul
 * claro. Sustituye a la propuesta inicial de papel gris claro con acento
 * purpura. Los codigos de tinta viven en colors.h; aqui solo los dos
 * INDICES DE PALETA que van directos a los registros del VIC-II.
 *
 * VERIFICADO (Dani, 5 sep 2026): $D020/$D021 cambian de color sin
 * necesitar la secuencia de desbloqueo $D02F,$47/$53 que si necesitan
 * los registros extendidos $D068-$D06A -- la suposicion heredada de
 * Math65 (decisiones.md 3.6) era correcta, y ahora esta comprobada en
 * este binario.
 *
 * La geometria del banner (sangria, ancho de caja, centrado del "65")
 * tambien la ajusto Dani sobre el emulador -- ver inicio.c.
 * ========================================================================= */

/* Indices de paleta VIC-II (0-15) para $D020 (borde) / $D021 (fondo).
 * Estos SI son el indice crudo, van al registro de hardware sin ninguna
 * traduccion PETSCII -- no confundir con los codigos de tinta de
 * colors.h. */
#define BORDE  15   /* gris claro (15): marco claro alrededor del fondo oscuro.
                       Invertido respecto a Math65 a proposito -- 1.1 */
#define FONDO  11   /* gris oscuro (11): sin cambios */

/* Pone borde/fondo, borra la pantalla y dibuja el arranque de MyLISP65.
 * Llamar UNA sola vez al arrancar, antes de leer nada del usuario. */
void mostrar_inicio(void);

#endif
