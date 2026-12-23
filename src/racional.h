#ifndef RACIONAL_H
#define RACIONAL_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP65 - Aritmetica exacta con racionales (Etapa 8)
 * =========================================================================
 * PIEZA NUEVA. No es un port: ni MyLISP_Next ni el hito2 de Math65 tienen
 * nada equivalente.
 *
 * POR QUE EXISTE
 * -----------------------------------------------------------------------
 * El tag TRAT existia desde la Etapa 1 y el lexer sabia leer literales
 * como 1/3, pero `EsNumerico()` era `TINT || TFLOAT`, asi que un racional
 * quedaba FUERA de las cuatro operaciones y de los cinco comparadores.
 * Se podia escribir, guardar, imprimir y comparar con EQUAL, y nada mas:
 * `(+ 1/3 1/3)` daba "se esperaba entero" y `(/ 1 3)` daba 0.
 *
 * Eso no era una regresion del port -- el codigo del Next es identico,
 * `EsNumerico` incluido. Lo que pasaba es que su REFERENCIA_TECNICA
 * describia un sistema de racionales ("siempre reducido por el MCD",
 * `(/ 4 6)` -> `2/3`) que su propio codigo nunca implemento, y que
 * probablemente venia del MYLISP.pas del QL. El banco de regresion lo
 * delataba desde el principio: `(CHECK 'div-rat (/ 1 3) 1/3)` fallaba, y
 * no se veia porque REGRESS.LSP imprimia "REGRESION-OK" incondicional.
 * Ver decisiones 8.3.
 *
 * EL MODELO
 * -----------------------------------------------------------------------
 * Un valor exacto es SIEMPRE un par (num, den) con den > 0. Un entero es
 * el caso den == 1, no un tipo aparte: eso hace que la mezcla de enteros
 * y racionales no necesite ni un solo caso especial en la aritmetica.
 *
 * Toda operacion devuelve el resultado NORMALIZADO: reducido por el MCD,
 * con el signo en el numerador, y colapsado a TINT cuando den == 1. Esa
 * es la razon de que `(EQUAL 1/2 2/4)` de T y de que `(EQUAL (+ 1/2 1/2) 1)`
 * tambien: hay UNA sola representacion de cada valor, asi que la igualdad
 * estructural que ya existia sigue valiendo sin tocarla.
 *
 * DESBORDAMIENTO
 * -----------------------------------------------------------------------
 * Los racionales desbordan MUCHISIMO antes que los enteros: sumar dos
 * fracciones multiplica denominadores, y en Calypsi `long` son 32 bits.
 * Cada operacion devuelve 0 si el resultado no cabe, y el llamante
 * levanta `ERR: desbordamiento` -- decision de Dani, y se aplico tambien
 * a la aritmetica entera, que hasta la Etapa 8 desbordaba EN SILENCIO.
 *
 * Un CAS que devuelve un numero incorrecto sin avisar es exactamente el
 * modo de fallo que este proyecto lleva toda la Etapa 7 persiguiendo.
 * ========================================================================= */

typedef struct {
    long num;
    long den;   /* SIEMPRE > 0 tras normalizar */
} Racional;

/* El mayor entero representable. El lexer ya rechaza literales por encima
 * (LEXERR_INT_OVERFLOW), asi que -2147483648 nunca entra por ahi y no hay
 * que tratar el caso asimetrico del complemento a dos. */
#define RACIONAL_MAXLONG 2147483647L

/* --- Enteros con deteccion de desbordamiento ---------------------------
 * Devuelven 1 si el resultado cabe (y lo dejan en *r), 0 si no.
 * La multiplicacion usa un camino rapido: si ambos operandos caben en
 * 15 bits el producto cabe seguro (46340^2 = 2 147 395 600 < MAXLONG) y
 * no hace falta la division de comprobacion, que en un 6502 es cara. */
int entero_sumar(long a, long b, long *r);
int entero_restar(long a, long b, long *r);
int entero_multiplicar(long a, long b, long *r);

/* --- Racionales --------------------------------------------------------
 * Todas devuelven 1 si el resultado cabe, 0 si desbordo. La division
 * devuelve 0 TAMBIEN si el divisor es cero: quien llama distingue los dos
 * casos mirando el divisor antes, porque los mensajes son distintos. */
int racional_sumar(const Racional *a, const Racional *b, Racional *r);
int racional_restar(const Racional *a, const Racional *b, Racional *r);
int racional_multiplicar(const Racional *a, const Racional *b, Racional *r);
int racional_dividir(const Racional *a, const Racional *b, Racional *r);

/* Compara a con b sin pasar por coma flotante. Deja -1, 0 o 1 en *signo.
 * Devuelve 0 si el producto cruzado desborda -- no se cae a float en
 * silencio a proposito: un comparador que a veces es exacto y a veces no
 * es peor que uno que avisa. */
int racional_comparar(const Racional *a, const Racional *b, int *signo);

/* Normaliza en el sitio: reduce por el MCD y pone el signo en el
 * numerador. No falla nunca (reducir solo puede achicar). */
void racional_normalizar(Racional *r);

/* --- Puente con el heap ------------------------------------------------ */

/* Lee una celda TINT o TRAT a un Racional. Devuelve 0 para cualquier otro
 * tag, TFLOAT incluido: el flotante NO es un valor exacto y mezclarlo aqui
 * seria justo la promocion silenciosa que MyLISP no hace. */
int racional_de_celda(CellIdx c, Racional *r);

/* Crea la celda de un valor exacto: normaliza, y devuelve un TINT si el
 * denominador queda en 1. Es la UNICA forma correcta de construir un
 * racional -- MakeRat() de heap_ops.c es el constructor crudo y no
 * normaliza nada. */
CellIdx racional_a_celda(const Racional *r);
CellIdx MakeRacional(long n, long d);

/* Valor aproximado, solo para cuando la operacion ya se sabe flotante. */
float racional_como_float(const Racional *r);

#endif
