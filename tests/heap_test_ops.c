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

#include "heap_test_ops.h"

/* Compilado SIN --string-literals=shifted-petscii (ver Makefile y
 * heap_test_ops.h): los literales de aqui son ASCII real, sin traducir. */

int test_ops_intern_x(unsigned int *i1, unsigned int *i2) {
    *i1 = InternSym("X");
    *i2 = InternSym("X");
    return (*i1 == *i2);
}

int test_ops_intern_distintos(unsigned int *i_car, unsigned int *i_cdr) {
    *i_car = InternSym("CAR");
    *i_cdr = InternSym("CDR");
    return (*i_car != *i_cdr);
}

int test_ops_nombre_es_x(unsigned int symidx, char *destino, unsigned int max) {
    char nombre[SYMLEN + 1];
    unsigned int i;

    SymtabGet(symidx, nombre);

    i = 0;
    while (nombre[i] != '\0' && (i + 1) < max) {
        destino[i] = nombre[i];
        i++;
    }
    destino[i] = '\0';

    return (nombre[0] == 'X' && nombre[1] == '\0');
}

int test_ops_symlen_trunca(unsigned int *i1, unsigned int *i2) {
    *i1 = InternSym("MIFUNCIONLARGA");
    *i2 = InternSym("MIFUNCIONCORTA");
    return (*i1 == *i2);   /* los dos son "MIFUNCIO" */
}

int test_ops_string_hola(CellIdx *idx, char *destino, unsigned int max) {
    char texto[MAXSTRLEN + 1];
    unsigned int i;

    *idx = MakeString("hola");
    if (HeapError) return 0;

    StrtabGet(GetStrIdx(*idx), texto);

    i = 0;
    while (texto[i] != '\0' && (i + 1) < max) {
        destino[i] = texto[i];
        i++;
    }
    destino[i] = '\0';

    return (texto[0] == 'h' && texto[1] == 'o' && texto[2] == 'l' &&
            texto[3] == 'a' && texto[4] == '\0');
}
