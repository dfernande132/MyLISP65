#include "pila_tareas.h"
#include "attic.h"

/* =========================================================================
 * Ver pila_tareas.h. El acceso es directo via __huge, replicando el
 * mecanismo de heap_ops.c (que a su vez viene de hito2/heap.c de
 * Math65). Desaparece todo el empaquetado a mano de bytes: en el Next
 * habia que serializar la tarea a un buffer de 8 bytes porque entre el
 * codigo y la pagina habia un cambio de banco; aqui la tarea es un
 * struct y se escribe campo a campo.
 * ========================================================================= */

/* Direcciones y tamanos: attic.h (un solo sitio los calcula). */

#define MAX_TAREAS MAX_TAREAS_ATTIC   /* 8192, mismo numero que el Next */

/* Una tarea: tipo + hasta tres CellIdx. En el Next eran 8 bytes
 * empaquetados a mano (tipo, c1, c2, c3, relleno); aqui es un struct de
 * 7 bytes que Calypsi empaqueta sin padding. No hay ningun sitio que
 * dependa del tamano exacto -- la direccion base se calcula con sizeof
 * y el indice lo hace el compilador. */
typedef struct {
    unsigned char kind;
    unsigned char relleno;   /* NO se usa: lleva sizeof(Tarea) de 7 a 8.
                              * 7 esta MEDIDO como tamano de ranura ROTO en
                              * cc6502 (decisiones 7.13) -- con el, una de
                              * cada ocho ranuras de la pila aterrizaba
                              * fuera de su zona, encima de la pila del GC.
                              * No habia dado la cara porque apilar y
                              * desapilar calculan la MISMA direccion
                              * equivocada, y porque los desvios caian en
                              * zona sin usar. (La segunda mitad de esta
                              * frase decia "y porque el GC solo corre entre
                              * expresiones, con la pila vacia" -- resulto
                              * FALSO: (CLEAN) corre desde dentro de una
                              * evaluacion. Ver decisiones 8.2.) */
    CellIdx c1;
    CellIdx c2;
    CellIdx c3;
} Tarea;

#define PILA_PTR ((Tarea __huge *) ATTIC_PILA_TAREAS)

static unsigned int tope = 0;   /* indice de la PRIMERA tarea libre */

unsigned int PilaTareasProfundidadMaxima = 0;

void PilaTareasInit(void) {
    tope = 0;
    PilaTareasProfundidadMaxima = 0;
}

unsigned int PilaTareasTope(void) {
    return tope;
}

void PilaTareasEmpujar(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3) {
    if (tope >= MAX_TAREAS) {
        if (!HeapError) HeapCausa = CAUSA_PILA;
        HeapError = 1;   /* reutilizamos la misma senal de agotamiento */
        ErrorFlag = 1;
        return;
    }
    PILA_PTR[tope].kind = kind;
    PILA_PTR[tope].c1 = c1;
    PILA_PTR[tope].c2 = c2;
    PILA_PTR[tope].c3 = c3;
    tope++;
    if (tope > PilaTareasProfundidadMaxima) PilaTareasProfundidadMaxima = tope;
}

void PilaTareasMutarCima(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3) {
    PILA_PTR[tope - 1].kind = kind;
    PILA_PTR[tope - 1].c1 = c1;
    PILA_PTR[tope - 1].c2 = c2;
    PILA_PTR[tope - 1].c3 = c3;
}

/* Descarta las tareas que queden por encima de nuevoTope. */
void PilaTareasRecortar(unsigned int nuevoTope) {
    if (tope > nuevoTope) tope = nuevoTope;
}

void PilaTareasDesapilar(void) {
    if (tope > 0) tope--;
}

/* En el Next esta funcion existia para leer los cuatro campos con UN
 * solo acceso paginado en vez de cuatro (el bucle principal del
 * evaluador la llama constantemente). Aqui esa optimizacion ya no
 * significa nada -- son cuatro lecturas de memoria normales -- pero se
 * conserva la firma para que eval_iterativo.c se porte sin tocar ni una
 * llamada. */
void PilaTareasLeerCima(unsigned char *kind, CellIdx *c1, CellIdx *c2, CellIdx *c3) {
    *kind = PILA_PTR[tope - 1].kind;
    *c1 = PILA_PTR[tope - 1].c1;
    *c2 = PILA_PTR[tope - 1].c2;
    *c3 = PILA_PTR[tope - 1].c3;
}

/* Acceso por indice, solo para que el GC pueda recorrer la pila entera y
 * marcar sus celdas. Ver pila_tareas.h. */
void PilaTareasLeerEn(unsigned int i, unsigned char *kind,
                      CellIdx *c1, CellIdx *c2, CellIdx *c3) {
    *kind = PILA_PTR[i].kind;
    *c1 = PILA_PTR[i].c1;
    *c2 = PILA_PTR[i].c2;
    *c3 = PILA_PTR[i].c3;
}
