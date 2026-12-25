#ifndef GC_H
#define GC_H

/* =========================================================================
 * MyLISP65 - Recolector de basura mark-sweep (Etapa 5)
 * =========================================================================
 * Puerto de src/gc.c/.h de MyLISP_Next, con UN cambio de fondo: el
 * marcado es ITERATIVO desde el primer dia. Ver el comentario de
 * MarkCell en gc.c.
 *
 * LiveUsagePercent() ya NO se declara aqui: vive en heap_ops.h desde la
 * Etapa 3a (es aritmetica sobre contadores del heap, y tenerla aqui
 * obligaba a que (STATUS) dependiera de este modulo).
 * ========================================================================= */

#include "heap_ops.h"

/* Profundidad maxima alcanzada por la pila de marcado, para diagnostico
 * -- no existe en el Next. Sirve para saber cuanta pila se usa de
 * verdad frente a la cota teorica. */
extern unsigned int GCProfundidadMaxima;

/* Recorre y marca todo lo alcanzable desde NIL_CELL, T_CELL, y las dos
   raices que se le pasen (normalmente T_CELL ya viene marcado aparte,
   pero se acepta como parametro por si en el futuro hay mas de una
   raiz fija) -- despues barre el heap principal y compacta strtab.
   NUNCA debe llamarse a mitad de una evaluacion (solo entre
   iteraciones del REPL/LOAD), igual que en MYLISP.pas -- de lo
   contrario, celdas temporales en la pila de C que el GC no puede ver
   podrian perderse. */
/* Cuantas veces ha corrido el recolector y cuantas celdas recupero la
 * ultima vez. El GC no imprime nada; estos dos numeros son la unica
 * forma de verlo, y los saca (STATUS). Ver decisiones 7.15. */
extern unsigned int GCVeces;
extern long GCUltimaRecuperadas;

void CollectGarbage(CellIdx raizExtra1, CellIdx raizExtra2);

/* Punto seguro del evaluador, entre dos pasos: recoge si queda poco. Ahi
   todo lo vivo cuelga de GlobalEnv, T, la pila de tareas y 'vivo' (el
   valor en curso). 'necesarias' son las celdas que el paso siguiente va a
   pedir de golpe (0 si son pocas). */
void GCPuntoSeguro(CellIdx vivo, unsigned int necesarias);

/* 1 si conviene disparar el GC ahora: LiveUsagePercent >= umbral, O
   nstrs >= umbral% de MAXSTR (la doble condicion evita que programas
   pesados en strings agoten strtab sin que el heap principal lo note).
   Pascal usa 80 en el REPL y 50 durante LOAD. */
int DeberiaDispararseGC(int umbralPorcentaje);

#endif