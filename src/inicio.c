/* NOTA (5 sep 2026): los comentarios que hablan de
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
#include "petscii_display.h"
#include <stdint.h>
#include "inicio.h"
#include "colors.h"
#include "messages.h"
#include "help.h"

/* 147 = PETSCII CLR/HOME (borrar pantalla + cursor arriba). */
#define PETSCII_CLR 147

/* =========================================================================
 * EL LOGO Y LA AYUDA VIVEN EN EL DISCO (1.1)
 * =========================================================================
 * Hasta la 1.0 el arte del logo eran cinco cadenas de 67 caracteres en
 * rodata mas banner_line(), que las dibujaba con espacios en video
 * inverso. Todo eso se ha retirado de aqui: ahora el arte esta en
 * BANNER.INI, en el disco, y lo dibuja volcar_fichero() de help.c con el
 * mismo sistema de marcas por linea que Math65 (marca '#' para arte de
 * bloques, '~' para el cambio a la tinta de acento).
 *
 * Dos razones, en este orden:
 *   1. La ventana de programa esta al 84,9% de 40 959 bytes. El arte y el
 *      texto de ayuda son datos, no codigo: en el disco no pagan ventana
 *      y pueden crecer.
 *   2. Dani puede editar el banner con cualquier editor de texto y sin
 *      recompilar. Esa propiedad es la razon por la que el formato usa
 *      marcas ASCII y no los bytes 18/146 en crudo -- ver help.c.
 *
 * RESPALDO: si BANNER.INI no esta (arrancado desde SD, disco distinto,
 * fichero borrado), se imprime MSG_BANNER_RESPALDO en texto plano con la
 * tinta del logo. NO se deja la pantalla muda y NO se vuelve a compilar
 * un logo de reserva: eso seria devolver a la ventana justo lo que este
 * cambio saca de ella.
 *
 * La geometria del arte (celda 8x16, palos verticales de 2 celdas, cuerpo
 * de 7 columnas para 5 filas) sigue valiendo y ahora vive documentada
 * junto al propio arte, en BANNER.INI.
 * ========================================================================= */

void mostrar_inicio(void) {
    /* Borde/fondo ANTES del CLR/HOME: asi la pantalla se borra ya con el
     * color de fondo definitivo, en vez de borrarse con el anterior y
     * cambiar despues. */
    *(volatile uint8_t *)0xD020UL = BORDE;
    *(volatile uint8_t *)0xD021UL = FONDO;

    putchar((char)PETSCII_CLR);

    putchar('\n');

    if (!volcar_fichero(BANNER_FICHERO, 0)) {
        /* Sin BANNER.INI: nombre en texto plano, con la tinta del logo.
         * Mismo criterio que el respaldo "M A T H 6 5" de Math65. */
        INK(COLOR_TITULO);
        fputs_ascii(MSG_BANNER_RESPALDO, stdout);
        putchar('\n');
        INK(COLOR_ENTRADA);
    }

    putchar('\n');

    /* Subtitulo: es la linea que dice QUE es esto, asi que va en la
     * tinta de mas contraste de la pantalla (blanco sobre gris oscuro,
     * 7.08). */
    INK(COLOR_SUBTITULO);
    fputs_ascii(MSG_TITULO, stdout);
    putchar('\n');

    /* Sello: etapa y procedencia. Es metadato -- se lee una vez y no
     * debe competir con el subtitulo, de ahi el gris claro (3.72). */
    INK(COLOR_VERSION);
    fputs_ascii(MSG_VERSION, stdout);
    putchar('\n');
    INK(COLOR_COPYRIGHT);
    fputs_ascii(MSG_COPYRIGHT, stdout);
    putchar('\n');

    /* ---------------------------------------------------------------
     * Velocidad de CPU (1.1). Se LEE del hardware, no se da por supuesta.
     *
     * Referencia del chipset del MEGA65:
     *   $D054 bit 6 = VFAST -- "MEGA65 FAST mode (40.5MHz)"
     *   $D031 bit 6 = FAST  -- "Enable C65 FAST mode (~3.5MHz)"
     *
     * Math65 fotografio los registros en Xemu antes de tocar nada
     * (su decisiones.md 3.144): D054=0x40, o sea VFAST YA PUESTO por el
     * KERNAL/BASIC antes de que corra una sola instruccion nuestra. Los
     * dos proyectos llevaban todo el desarrollo a 40,5 MHz sin saberlo,
     * y el POKE 0,65 que se creia necesario no cambiaba ningun registro.
     *
     * Por eso esto son tres cadenas y no un literal con el numero: si
     * algun dia arranca en otro modo, la linea lo dira en vez de mentir.
     * Va en la tinta del metadato, con la version y el copyright.
     * --------------------------------------------------------------- */
    INK(COLOR_VERSION);
    fputs_ascii(MSG_CPU_PREFIJO, stdout);
    if (*(volatile uint8_t *)0xD054UL & 0x40) {
        fputs_ascii(MSG_CPU_VFAST, stdout);
    } else if (*(volatile uint8_t *)0xD031UL & 0x40) {
        fputs_ascii(MSG_CPU_FAST, stdout);
    } else {
        fputs_ascii(MSG_CPU_LENTA, stdout);
    }
    putchar('\n');

    putchar('\n');

    /* Instrucciones: es lo unico que un usuario nuevo TIENE que leer,
     * asi que van tambien en la tinta fuerte, no en COLOR_INSTRUC
     * (azul claro, 2.85 sobre este fondo). COLOR_INSTRUC se deja como
     * esta porque main.c lo usa para otras cosas -- ver la nota de
     * colors.h. */
    INK(COLOR_SUBTITULO);
    fputs_ascii(MSG_INSTRUCCIONES, stdout);
    putchar('\n');
    fputs_ascii(MSG_ESCRIBE_BYE, stdout);
    putchar('\n');
    putchar('\n');

    INK(COLOR_ENTRADA);
}
