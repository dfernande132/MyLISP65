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

#include <stdint.h>
#include "consola.h"
#include "petscii_display.h"

char ascii_a_petscii_pantalla(char c) {
    unsigned char uc = (unsigned char)c;
    if (uc >= 97 && uc <= 122) {
        return (char)(uc - 32);
    }
    if (uc >= 65 && uc <= 90) {
        return (char)(uc + 128);
    }
    return c;
}

void fputs_ascii(const char *s) {
    while (*s != '\0') {
        con_putchar(ascii_a_petscii_pantalla(*s));
        s++;
    }
}

/* AÑADIDO EN MyLISP65 -- ver petscii_display.h.
 *
 * Selecciona el banco de fuente con mayusculas+minusculas en vez del de
 * mayusculas+graficos. Es SOLO LA MITAD del arreglo del charset:
 * resuelve que fuente esta activa en pantalla, pero no que bytes
 * contienen los literales compilados -- de eso se encarga
 * --string-literals=shifted-petscii (ver Makefile). Hacen falta las dos
 * cosas a la vez (decisiones.md de Math65, 3.1/3.3).
 *
 * Verificado en Math65 contra el fuente real de mega65-libc (src/conio.c,
 * setlowercase() -> setcharsetaddr(0x2D800), repartido entre $D068-$D06A).
 * El desbloqueo $D02F,$47 / $D02F,$53 del modo de E/S extendido del
 * VIC-IV es imprescindible antes de tocar esos registros. */
void mega65_set_lowercase_charset(void) {
    *(volatile uint8_t *)0xD02FUL = 0x47;
    *(volatile uint8_t *)0xD02FUL = 0x53;

    *(volatile uint8_t *)0xD068UL = 0x00;
    *(volatile uint8_t *)0xD069UL = 0xD8;
    *(volatile uint8_t *)0xD06AUL = 0x02;
}
