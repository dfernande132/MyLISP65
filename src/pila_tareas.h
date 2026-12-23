#ifndef PILA_TAREAS_H
#define PILA_TAREAS_H

/* =========================================================================
 * MyLISP65 - Pila de tareas del evaluador iterativo (Etapa 3a)
 * =========================================================================
 * Puerto de src/pila_tareas.h/.c de MyLISP_Next. El catalogo de tareas
 * y la API son IDENTICOS; lo unico que cambia es donde vive la pila y
 * como se accede a ella, igual que paso con el heap en la Etapa 1:
 *
 *   Next   : 8 paginas de 8K (82-89) tras el heap, con DI + cambio de
 *            MMU2 + memcpy en cada acceso.
 *   MEGA65 : un array de structs en Attic RAM detras de symtab, con
 *            acceso directo por puntero __huge. Sin paginar, sin
 *            empaquetar/desempaquetar a mano.
 *
 * MAX_TAREAS se queda en 8192, el mismo numero que el Next, por el
 * mismo criterio que MAXCELL: que cualquier divergencia de
 * comportamiento sea un bug de port y no una diferencia de tamano.
 * Cuestan 64 KB de Attic RAM de los 8 MB.
 *
 * Esta pila es LA razon de ser del evaluador iterativo: la profundidad
 * de recursion de un programa LISP vive aqui, no en la pila de llamadas
 * del 6502 -- que son 256 bytes y se agota, medido, en 84 marcos
 * (decisiones 3.10).
 * ========================================================================= */

#include "heap_ops.h"

/* Tipos de tarea del evaluador iterativo. Prototipo minimo: solo los
   necesarios para atomos/simbolos/aplicacion de funcion. IF/COND/
   SECUENCIA (PROGN/LET/cuerpo de LAMBDA) se anaden despues, una vez
   probado el mecanismo basico con recursion de verdad profunda. */
#define TAREA_EVAL_EXPR    0   /* c1=expr, c2=env */
#define TAREA_EVAL_ARGS    1   /* c1=pendientes, c2=evaluados(invertidos), c3=env */
#define TAREA_APLICAR_FN   2   /* c1=argsExpr(resto sin evaluar), c2=env -- esperando el valor de la funcion */
#define TAREA_APLICAR_ARGS 3   /* c1=fn, c2=env -- esperando la lista de argumentos evaluada */
#define TAREA_IF_ESPERANDO 4   /* c1=ramaThen, c2=restoRamas (else, o NIL), c3=env -- esperando el valor del test */
#define TAREA_APLICAR_BUILTIN 5   /* c1=simbolo(celda TSYM), c2=env -- esperando la lista de argumentos evaluada */
#define TAREA_SECUENCIA 6         /* c1=expresiones pendientes, c2=env -- PROGN/cuerpo de funcion/cuerpo de LET */
#define TAREA_LET_ESPERANDO_BINDINGS 7   /* c1=cuerpo, c2=envOriginal -- esperando el frame de bindings ya evaluado */
#define TAREA_LET_BINDINGS 8      /* c1=bindings pendientes (SIN avanzar hasta que vuelve el valor), c2=frame acumulado, c3=envOriginal */
#define TAREA_AND_ESPERANDO 9     /* c1=pendientes, c2=env */
#define TAREA_OR_ESPERANDO 10     /* c1=pendientes, c2=env */
#define TAREA_COND_ESPERANDO 11   /* c1=clausulaActual, c2=clausulasRestantes, c3=env */
#define TAREA_DEFINE_ESPERANDO 12 /* c1=nombre */

void PilaTareasInit(void);
unsigned int PilaTareasTope(void);   /* cuantas tareas hay puestas ahora mismo -- para llamadas anidadas */

void PilaTareasEmpujar(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3);
void PilaTareasMutarCima(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3);
void PilaTareasDesapilar(void);
void PilaTareasRecortar(unsigned int nuevoTope);

/* lee kind+c1+c2+c3 de la cima con UN solo acceso paginado, en vez de
   hasta cuatro (una llamada, un DI/cambio de MMU2/copia/restaurar/EI
   en total) -- eval_iterativo.c la usa en el bucle principal, que se
   ejecuta muchisimas veces por cada evaluacion */
void PilaTareasLeerCima(unsigned char *kind, CellIdx *c1, CellIdx *c2, CellIdx *c3);

/* Lee la tarea 'i' (0 = la del fondo). Existe SOLO para el GC: las tres
 * celdas de cada tarea viva son RAICES, y sin poder recorrer la pila no
 * hay forma de marcarlas. Ver el bloque de CollectGarbage en gc.c y la
 * entrada 8.2 de decisiones_mylisp65.md. No la use nadie mas: el
 * evaluador solo toca la cima, y esa es la disciplina que hace que la
 * pila sea facil de razonar. */
void PilaTareasLeerEn(unsigned int i, unsigned char *kind,
                      CellIdx *c1, CellIdx *c2, CellIdx *c3);

/* diagnostico: profundidad maxima de tareas alcanzada, para calibrar
   cuantas paginas hacen falta de verdad */
extern unsigned int PilaTareasProfundidadMaxima;

#endif