#ifndef EVAL_ITERATIVO_H
#define EVAL_ITERATIVO_H

#include "heap_ops.h"

/* Evaluador iterativo (prototipo minimo, sesion 20/07/2026): mismo
   resultado que Eval() para atomos/simbolos/aplicacion de funcion,
   pero SIN recursion de C -- toda la "profundidad" vive en la pila
   de tareas paginada (pila_tareas.h), no en SP. Limitacion deliberada
   de este prototipo: cuerpos de funcion de UNA sola expresion (sin
   secuencia tipo PROGN todavia), sin IF/COND/builtins -- se anaden
   despues de confirmar que el mecanismo aguanta recursion de verdad
   profunda. */
CellIdx EvalIterativo(CellIdx exprInicial, CellIdx envInicial);

/* Invalida la cache de simbolos especiales (ver Simbolo() en
   eval_iterativo.c) -- necesario cada vez que se reinterna todo desde
   cero (NEW), porque los indices de simbolo pueden cambiar y la cache
   seguiria devolviendo los viejos, ya invalidos. */
void EvalIterativoReset(void);

/* -------------------------------------------------------------------
 * GUARD DE PROFUNDIDAD DE REENTRADA -- pieza NUEVA de la Etapa 8.
 * -------------------------------------------------------------------
 * EvalIterativo() no consume pila de C por nivel de LISP: para eso
 * existe la pila de tareas en Attic RAM. Pero SI se puede reentrar a
 * si misma, y entonces cada reentrada cuesta un marco de C entero.
 * Hay dos caminos, los dos reales:
 *
 *   1. El builtin (EVAL x). AplicarBuiltin() llama a Eval(), que es
 *      EvalIterativo(). Como el argumento llega ya evaluado, la
 *      profundidad la fija el DATO, no el texto del programa:
 *      (EVAL '(EVAL '(EVAL ...))) anida tanto como el usuario quiera.
 *   2. DoLoad(), que evalua las expresiones del fichero llamando a
 *      Eval(). Aporta UN nivel como mucho -- el LOAD anidado ya lo
 *      corta la bandera 'cargando' de load.c.
 *
 * Era la UNICA ruta de recursion sin acotar del proyecto: el parser
 * (PROFUNDIDAD_MAXIMA) y el printer (PROFUNDIDAD_MAXIMA_PRINT) ya
 * tenian el suyo, el marcado del GC es iterativo con pila en Attic y
 * EQUAL usa EQSTACK. Y el manual de Calypsi avisa de que una pila
 * insuficiente "corrompe otros datos" SIN dar error, o sea que el
 * modo de fallo no es un mensaje: es basura silenciosa.
 *
 * EL TOPE NO ESTA CALIBRADO CONTRA cstack, y hay que decirlo claro:
 * la medicion de cstack se descarto a proposito en la Etapa 8 (la
 * ventana esta al 76,5% y no aprieta), asi que NO existe un numero que
 * diga cuantos niveles caben en los 4096 bytes. Lo que si esta medido
 * es el uso REAL, en el banco de host con el fichero entero:
 *
 *     REGRESS.LSP completo -> pico 2
 *
 * Ese 2 sale del CHECK de metaprogramacion (`(EVAL '(+ 2 3))`) dentro
 * de una expresion que ya se estaba evaluando. El REPL solo es 1.
 *
 * 8 es CUATRO VECES el peor caso medido y sigue siendo un numero
 * pequeno. La asimetria manda: pasarse por abajo da un mensaje de
 * error visible y recuperable; pasarse por arriba da corrupcion
 * silenciosa de memoria, que es lo que el manual de Calypsi promete y
 * lo que este proyecto ya ha pagado una vez. Ante la duda, bajo.
 *
 * Y se puede subir SIN RECOMPILAR, porque el tope efectivo es la
 * VARIABLE y no la constante -- mismo truco que ParserTope, que existe
 * justamente porque Math65 tuvo que recompilar en cada iteracion de esa
 * misma medida (su 3.79/3.81/3.82). (STATUS) publica el pico, asi que
 * si alguna vez sale "eval 8/8" hay dato para decidir, no una
 * corazonada.
 * ------------------------------------------------------------------- */
/* BAJADO DE 8 A 6 -- MEDIDO. El 8 original era una suposicion mia.
 *
 * Cada nivel de reentrada cuesta 713 bytes de cstack EXACTOS: cinco
 * puntos medidos en Xemu (serie EV1..EV5), recta perfecta sin desviarse
 * un byte. La formula es
 *
 *     usados = 713 x profundidad - 1181
 *
 *     profundidad 3   958 B   23%   (uso real medido en la Etapa 8)
 *     profundidad 6  3097 B   76%   <- este tope
 *     profundidad 7  3810 B   93%   (el maximo que todavia cabe)
 *     profundidad 8  4523 B  110%   -> DESBORDA
 *
 * OJO: la primera version de esta nota daba la serie desplazada en uno
 * (decia que 6 era el 93% y que 7 desbordaba). Corregido el 13 nov 2026
 * al volver a medir con el tope ya en 6: EV5 da 3097, el mismo valor que
 * EV4 daba con el tope en 8, lo que fija la correspondencia.
 *
 * El modo de fallo es el peor posible: debajo del cstack estan 'data' y
 * luego 'code', asi que el desbordamiento REESCRIBE EL PROGRAMA y salta
 * al monitor del MEGA65 sin dar ningun error. Reproducido tambien con el
 * binario de la 1.0 PUBLICADA -- el fallo esta en lo que la gente se ha
 * descargado, no es un defecto introducido por la 1.1.
 *
 * POR QUE 6 Y NO 7, que es el maximo que cabe: los 999 bytes que sobran
 * a profundidad 6 son el colchon del CASO COMBINADO que no esta medido
 * -- imprimir una estructura profunda desde dentro de un eval profundo.
 * El printer cuesta ~82 bytes por nivel (medido: 2760 a profundidad 30)
 * y su tope de 32 le permite ~2900 el solo. A profundidad 7 de eval
 * quedarian 286 bytes y cualquier impresion profunda simultanea
 * desbordaria. Decision de Dani, 13 nov 2026.
 *
 * El 8 original se justifico como "conservador porque el evaluador es
 * iterativo". La premisa era cierta y la conclusion falsa: el evaluador
 * no gasta cstack por nivel de LISP, pero si por cada REENTRADA desde un
 * builtin, y nunca medi cuanto.
 *
 * RIESGO ABIERTO: los 713 se midieron por el camino del builtin EVAL. La
 * reentrada por LOAD arrastra ademas los buferes de fichero y puede
 * costar mas por nivel; esa serie no esta medida. */
#define PROFUNDIDAD_EVAL_MAXIMA 6

/* Tope efectivo, calibrable en caliente. Cuesta dos bytes. */
extern int EvalTope;

/* Diagnostico: reentradas simultaneas maximas vistas desde el ultimo
 * EvalIterativoReset(). Lo publica (STATUS) para poder calibrar
 * EvalTope con un numero medido en vez de a ojo. */
extern int EvalProfundidadMaxima;

#endif