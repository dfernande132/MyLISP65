#ifndef NUMPRINT_H
#define NUMPRINT_H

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

/* =========================================================================
 * Math65 - Impresion de numeros sin printf() (Hito 0)
 * =========================================================================
 * Sacado de main.c a un fichero propio porque ya se habia duplicado dos
 * veces (main.c, luego heap_test.c) -- la nota que se dejo en
 * decisiones.md al duplicarlo la primera vez decia explicitamente "si se
 * repite una tercera vez, sacarlo a su propio modulo". Al añadir el
 * primer test de TFLOAT en heap_test.c iba a repetirse, asi que toca
 * ahora.
 *
 * Sigue siendo necesario por el mismo motivo de siempre: los ficheros
 * que compilan con --string-literals=shifted-petscii no pueden usar
 * printf() con especificadores de formato ("%u", "%ld"...), porque el
 * flag tambien traduce esos literales de caracter y printf() deja de
 * reconocerlos (decisiones.md, seccion 3.4).
 * ========================================================================= */

/* Imprime un unsigned long en decimal, sin ceros a la izquierda. */
void print_udec(unsigned long v);

/* Igual que print_udec pero con signo. */
void print_dec(long v);

/* Impresion aproximada de un float, a mano, con 6 decimales fijos. NO es
 * el pretty printer real de Math65 (seccion 13 de la arquitectura, mucho
 * mas adelante) -- solo para verificar a ojo, en programas de prueba,
 * que un valor se guardo/leyo correctamente. */
void print_float_approx(float v);

/* -------------------------------------------------------------------------
 * AÑADIDO EN MyLISP65 -- esta funcion NO existe en numprint.h de Math65.
 * Todo lo de arriba es copia byte a byte de hito2/numprint.h; esto es lo
 * unico que diverge, y se anade en vez de modificar print_float_approx()
 * para que las tres funciones originales sigan siendo identicas en los
 * dos proyectos (un bug en ellas se arregla con el mismo diff en ambos).
 *
 * Redondea (mitad hacia arriba). Muy grandes o muy pequenos salen como
 * mantisa y exponente (1.0000E10), que el lector acepta. MyLISP_Next y los
 * MyLISP que no se han puesto al dia truncan.
 *
 * Motivo: printer.c de MyLISP_Next imprime los flotantes con
 * printf("%.4f") -- CUATRO decimales. print_float_approx() hace SEIS
 * fijos. Como la salida de CAS.LSP se va a comparar contra la del Next
 * expresion por expresion, el numero de decimales no es un detalle
 * cosmetico: es parte de lo que se esta verificando.
 *
 * En el binario final solo se enlaza la que se use de verdad: el
 * enlazador de Calypsi hace tree-shaking a nivel de FRAGMENTO, no de
 * objeto (comprobado en Math65, decisiones.md 3.71), asi que tener las
 * dos declaradas no cuesta bytes en el .prg del REPL.
 * ------------------------------------------------------------------- */
void print_float_dec(float v, unsigned char decimales);

#endif
