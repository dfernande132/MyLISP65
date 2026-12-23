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

#include "consola.h"
#include "printer.h"
#include "numprint.h"
#include "petscii_display.h"


/* Compilado CON --string-literals=shifted-petscii (ver Makefile). */

int PrinterProfundidadMaxima = 0;

static int profundidad = 0;

void PrintExpr(CellIdx idx) {
    /* locales automaticos (NO static): PrintExpr es recursiva (el caso
     * TPAIR se llama a si misma), asi que cada invocacion necesita su
     * propia copia -- si fueran static, dos llamadas anidadas (una
     * lista dentro de otra) compartirian la misma variable y se
     * corromperian entre si. Este razonamiento es del original y sigue
     * valiendo igual en Calypsi: es logica de C, no de CPU. */
    CellIdx inner, numcell, dencell;
    char nombre[SYMLEN + 1];
    char texto[MAXSTRLEN + 1];

    if (profundidad >= PROFUNDIDAD_MAXIMA_PRINT) {
        /* Sin letras: el flag PETSCII no toca estos caracteres. */
        fputs_ascii("...");
        return;
    }
    profundidad++;
    if (profundidad > PrinterProfundidadMaxima) {
        PrinterProfundidadMaxima = profundidad;
    }

    switch (GetTag(idx)) {
        case TNIL:
            fputs_ascii("NIL");
            break;

        case TSYM:
            SymtabGet(GetSymIdx(idx), nombre);
            fputs_ascii(nombre);
            break;

        case TSTRING:
            StrtabGet(GetStrIdx(idx), texto);
            con_putchar('"');
            fputs_ascii(texto);
            con_putchar('"');
            break;

        case TINT:
            print_dec(GetIntValue(idx));
            break;

        case TRAT:
            inner   = GetCar(idx);
            numcell = GetCar(inner);
            dencell = GetCdr(inner);
            print_dec(GetIntValue(numcell));
            con_putchar('/');
            print_dec(GetIntValue(dencell));
            break;

        case TFLOAT:
#ifdef MYLISP_SIN_FLOTANTES
            fputs_ascii("(float)");
#else
            /* cuatro decimales, como el printf("%.4f") del original */
            print_float_dec(GetFloatValue(idx), 4);
#endif
            break;

        case TPAIR:
            con_putchar('(');
            PrintExpr(GetCar(idx));
            idx = GetCdr(idx);
            /* Sobre el CDR se avanza en BUCLE, no recursando: una lista
             * de 500 elementos cuesta un solo nivel de profundidad. */
            while (GetTag(idx) == TPAIR) {
                con_putchar(' ');
                PrintExpr(GetCar(idx));
                idx = GetCdr(idx);
            }
            if (GetTag(idx) != TNIL) {
                con_putchar(' ');
                con_putchar('.');
                con_putchar(' ');
                PrintExpr(idx);
            }
            con_putchar(')');
            break;

        default:
            con_putchar('?');
            break;
    }

    profundidad--;
}
