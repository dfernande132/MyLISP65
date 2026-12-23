/* Sustituto de io.c para los arneses: enlazan eval.o, que referencia
 * IoBuiltin, pero no prueban el disco, y con io.o entero no caben (llevan
 * el cstack dentro de la ventana). */
#include "io.h"
#include "eval.h"

CellIdx IoBuiltin(unsigned int sym, CellIdx args) {
    (void)sym;
    (void)args;
    return NIL_CELL;
}
