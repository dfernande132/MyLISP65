#include "consola.h"
#include "input.h"

/* GETIN, rutina del KERNAL de los Commodore desde el PET/C64, en $FFE4.
 * Mismo estilo que usa el propio MEGA65-SDK para llamar al KERNAL desde
 * C (ver contrib/MEGA65-SDK/src/stub_write.c: CHROUT se define igual,
 * como un puntero a funcion a una direccion fija). A diferencia de
 * CHRIN, GETIN no activa el editor de pantalla -- solo saca la
 * siguiente tecla del buffer de teclado, o devuelve 0 si no hay
 * ninguna esperando. */
#define KERNAL_GETIN ( (unsigned char (*)(void)) 0xffe4 )

/* Codigos PETSCII de las dos teclas que gestionamos de forma especial.
 * 13 = RETURN. 20 = DEL/INST -- ademas de ser lo que GETIN devuelve al
 * pulsar esa tecla, es tambien un byte que, escrito con CHROUT (via
 * putchar aqui), el driver de pantalla interpreta como "borra el
 * caracter anterior" -- eso es lo que nos deja hacer el eco visual del
 * borrado sin reimplementar el movimiento de cursor a mano. */
#define TECLA_RETURN 13
#define TECLA_DEL    20

size_t leer_linea(char *destino, size_t max) {
    size_t n = 0;
    unsigned char c;

    for (;;) {
        do {
            c = KERNAL_GETIN();
        } while (c == 0); /* 0 = no hay tecla esperando en el buffer */

        if (c == TECLA_RETURN) {
            break;
        }

        if (c == TECLA_DEL) {
            /* La proteccion esta aqui: si n == 0 no hay nada que
             * borrar todavia, y no se hace ni el eco ni se toca el
             * indice -- asi es imposible invadir el "> " del prompt,
             * porque nunca delegamos en el editor de pantalla. */
            if (n > 0) {
                n--;
                con_putchar((char)TECLA_DEL);
            }
            continue;
        }

        if (n < max) {
            destino[n++] = (char)c;
            con_putchar((char)c);
        }
        /* si el buffer ya esta lleno, la tecla se ignora sin eco */
    }

    destino[n] = '\0';
    con_putchar('\n'); /* GETIN no hace su propio salto de linea al pulsar RETURN */
    return n;
}

/* -------------------------------------------------------------------------
 * petscii_input_to_ascii()
 * ---------------------------------------------------------------------
 * Frontera de ENTRADA. Tabla derivada MIDIENDO bytes reales del teclado
 * (decisiones.md 3.5 de Math65), no de como "deberia" ser PETSCII:
 *   - Tecla SIN Shift  -> byte 65-90    -> +32  (el usuario quiso minuscula)
 *   - Tecla CON Shift  -> byte 193-218  -> -128 (el usuario quiso mayuscula)
 *   - Todo lo demas (digitos, parentesis, comillas, operadores) ya
 *     coincide con ASCII y se deja intacto.
 * Verificado en la Etapa 0 con parentesis, comilla simple y comillas
 * dobles, que es lo que LISP usa en cada linea.
 * ------------------------------------------------------------------- */
static void petscii_input_to_ascii(char *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (c >= 65 && c <= 90) {
            buf[i] = (char)(c + 32);
        } else if (c >= 193 && c <= 218) {
            buf[i] = (char)(c - 128);
        } else if (c == 160) {
            buf[i] = ' ';   /* Shift+Espacio: se cuela al teclear parentesis */
        }
    }
}

int leer_teclado(char *destino, int max) {
    size_t n = leer_linea(destino, (size_t)max);
    petscii_input_to_ascii(destino, n);
    return 1;   /* el teclado nunca da EOF: siempre hay una linea mas */
}
