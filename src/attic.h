#ifndef ATTIC_H
#define ATTIC_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP65 - Mapa de la Attic RAM (Etapa 5)
 * =========================================================================
 * UN solo sitio calcula donde empieza cada zona. Antes las constantes
 * estaban duplicadas en heap_ops.c, pila_tareas.c y gc.c, cada una
 * recalculando la cadena por su cuenta -- y al ir a anadir una cuarta
 * zona (la pila de EQUAL) quedo claro que eso es una bomba de relojeria:
 * si dos modulos discrepan en un tamano, se pisan datos en Attic RAM sin
 * ningun sintoma hasta mucho despues.
 *
 * Todas las direcciones se ENCADENAN con los tamanos declarados, ninguna
 * se escribe a mano. Cambiar MAXCELL o MAXSTR recoloca todo solo.
 *
 * TAM_CELDA_ATTIC es 8 porque sizeof(Cell) esta CONFIRMADO en 8 en Xemu
 * (decisiones 2.8) -- no se puede usar sizeof() aqui porque el struct Cell
 * es privado de heap_ops.c, y sacarlo a la cabecera solo para esto seria
 * exponer el formato de celda a todo el proyecto.
 *
 * -------------------------------------------------------------------------
 * REGLA OBLIGATORIA AL ESCRIBIR CODIGO QUE TOQUE ESTAS ZONAS
 * -------------------------------------------------------------------------
 *
 *     UN SOLO ACCESO A PUNTERO __huge POR SENTENCIA.
 *
 * Si hacen falta dos valores de Attic RAM, se leen a variables locales
 * PRIMERO y se combinan DESPUES:
 *
 *     MAL:   total = PTR[8] | (PTR[9] << 8);
 *     BIEN:  lo = PTR[8];
 *            hi = PTR[9];
 *            total = lo | (hi << 8);
 *
 * NO es estilo, es una limitacion MEDIDA del compilador. Math65
 * (decisiones.md 3.124 de ese proyecto, 6 sep 2026) lo aislo en Xemu con
 * un diagnostico que imprimia cada byte por separado: los dos operandos
 * se leen bien (b8=40, b9=0) y el resultado de "40 | (0 << 8)" sale 0.
 * cc6502 no resuelve bien dos accesos al MISMO puntero __huge dentro de
 * una unica expresion -- todo apunta a que reutiliza el registro de
 * puntero de 32 bits y el segundo acceso pisa el resultado parcial del
 * primero, aunque eso ultimo no se ha podido confirmar leyendo el
 * ensamblador (cc6502 es cerrado). El SINTOMA si es reproducible y la
 * solucion esta verificada.
 *
 * MyLISP65 esta LIMPIO a fecha de hoy: auditados los seis punteros
 * (HEAP_PTR, SYMTAB_PTR, STRTAB_PTR, PILA_PTR, GCSTACK_PTR, EQSTACK_PTR),
 * cero sentencias con dos accesos. Pero aqui el riesgo es MAYOR que en
 * Math65: alli el heap se toca siempre a traves de funciones, que
 * secuencian el acceso por construccion, mientras que gc.c, pila_tareas.c
 * y eval.c de este proyecto usan las macros DIRECTAMENTE. Un
 * "if (PILA_PTR[t].kind == X && PILA_PTR[t].c1 == Y)" escrito sin pensar
 * reintroduce el fallo.
 *
 * Y OJO: el tamiz de gcc NO puede cazar esto. Ahi __huge se compila con
 * -D__huge= a un puntero normal y la expresion funciona perfectamente.
 * Para lo que dependa del compilador o del hardware, el unico juez es
 * Xemu.
 * ========================================================================= */

#define ATTIC_BASE          0x8000000UL

/* Los cuatro tamanos de ranura son POTENCIA DE DOS a proposito: 8, 64, 16
 * y 8. Ver el bloque de heap_ops.h -- cc6502 calcula mal las direcciones
 * con otros tamanos (medido: 7, 37 y 61 rotos). Antes de cambiar
 * cualquiera de estas constantes, comprobar que el nuevo tamano de ranura
 * sigue siendo potencia de dos, y pasar mylisp65_mult_test.prg. */
#define TAM_CELDA_ATTIC     8
#define TAM_STRSLOT_ATTIC   (MAXSTRLEN + 1)
#define TAM_SYMSLOT_ATTIC   (SYMLEN + 1)
#define TAM_TAREA_ATTIC     8
#define MAX_TAREAS_ATTIC    8192

/* Celdas del heap */
#define ATTIC_HEAP          ATTIC_BASE

/* Tabla de textos, justo detras */
#define ATTIC_STRTAB        (ATTIC_HEAP + (unsigned long)MAXCELL * TAM_CELDA_ATTIC)

/* Tabla de simbolos */
#define ATTIC_SYMTAB        (ATTIC_STRTAB + (unsigned long)MAXSTR * TAM_STRSLOT_ATTIC)

/* Pila de tareas del evaluador iterativo */
#define ATTIC_PILA_TAREAS   (ATTIC_SYMTAB + (unsigned long)MAXSYM * TAM_SYMSLOT_ATTIC)

/* Pila de marcado del GC (cota: MAXCELL entradas de 2 bytes) */
#define ATTIC_GCSTACK       (ATTIC_PILA_TAREAS + (unsigned long)MAX_TAREAS_ATTIC * TAM_TAREA_ATTIC)

/* Pila de comparacion de EQUAL (cota: MAXCELL entradas de 4 bytes) */
#define ATTIC_EQSTACK       (ATTIC_GCSTACK + (unsigned long)MAXCELL * 2UL)

/* Mapa de remapeo de CompactarStrtab() -- MAXSTR bytes.
 *
 * Vivia como 'static unsigned char strMap[MAXSTR]' en gc.c, o sea en
 * freeSpace (0x1600-0x1eff, 2304 bytes en total). Al subir MAXSTR de 50
 * a 200 pasaba a ocupar 200 de esos bytes, y freeSpace estaba ya al
 * 91,1% con 206 libres: los cinco buffers afectados por los limites
 * nuevos pedian 230 bytes y no cabian por 24. De esos 230, 150 eran
 * SOLO este mapa (decisiones 7.12).
 *
 * Su sitio natural es Attic RAM y no la region escasa: es memoria de
 * TRABAJO del GC, se usa una vez por recoleccion y se reinicia entera al
 * empezar. El GC ya guarda aqui su pila de marcado (ATTIC_GCSTACK), asi
 * que no se inventa nada -- se aplica el mismo criterio a la otra
 * estructura de trabajo que le quedaba fuera. */
#define ATTIC_STRMAP        (ATTIC_EQSTACK + (unsigned long)MAXCELL * 4UL)

/* Primer byte libre detras de todo lo anterior -- si algun dia hace
 * falta otra zona, empieza aqui y se anade como las de arriba. */
#define ATTIC_LIBRE         (ATTIC_STRMAP + (unsigned long)MAXSTR)

#endif
