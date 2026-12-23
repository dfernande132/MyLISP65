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

#include <string.h>
#include "commands.h"

/* Compilado SIN --string-literals=shifted-petscii (ver Makefile y la
 * nota en commands.h) -- estos bytes, y los literales de caracter de
 * abajo, deben quedarse en ASCII real. */
const char *CMD_BYE = "BYE";

/* 1.1: HELP, sin parentesis, igual que en la version del Spectrum Next
 * ("HELP  This help (without parentheses)" en su texto de ayuda). No es
 * una forma LISP: no se evalua, no devuelve valor y no puede aparecer
 * dentro de una expresion. Por eso vive aqui y no en la tabla de
 * despacho de eval.c -- meterlo alli costaria una entrada de tabla y
 * haria valido (CAR (HELP)), que no significa nada. */
const char *CMD_HELP = "HELP";

/* Buffer de trabajo a nivel de fichero. La linea completa puede ser de
 * hasta MAXLEN (500) caracteres, pero aqui solo interesan las primeras
 * posiciones: cualquier entrada mas larga que el comando mas largo NO es
 * un comando, y se puede descartar sin copiarla entera. */
#define TAM_COMANDO 16

/* Comparacion comun a todas las palabras de comando. Se extrajo al
 * anadir HELP en la 1.1: con dos comandos, duplicar el bucle de
 * mayusculas era duplicar tambien la comprobacion de longitud, que es la
 * parte facil de olvidar. */
static int es_comando(const char *linea, const char *palabra) {
    char buf[TAM_COMANDO];
    int i = 0;

    while (linea[i] != '\0' && i < TAM_COMANDO - 1) {
        char c = linea[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 32);
        }
        buf[i] = c;
        i++;
    }
    buf[i] = '\0';

    /* Si la linea era mas larga que el buffer, no puede ser un comando:
     * buf lleva solo un prefijo truncado y strcmp lo rechazaria de todos
     * modos, pero se comprueba explicitamente para que la intencion
     * quede clara y no dependa de esa coincidencia. */
    if (linea[i] != '\0') {
        return 0;
    }

    return strcmp(buf, palabra) == 0;
}

int es_comando_bye(const char *linea) {
    return es_comando(linea, CMD_BYE);
}

int es_comando_help(const char *linea) {
    return es_comando(linea, CMD_HELP);
}