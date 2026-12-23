/* =========================================================================
 * FICHERO DORMIDO -- NO SE COMPILA (retirado del Makefile el 13 nov 2026)
 * =========================================================================
 * Cumplio su funcion: con el se midieron los 713 bytes por nivel de
 * reentrada de EVAL, los ~82 del printer y los ~8 del parser, y con esos
 * numeros se corrigio EvalTope. Se retira del build porque son 0,8 puntos
 * de ventana de instrumentacion que no deben viajar en una release.
 *
 * NO se borra: la 1.2 tiene pendiente atacar los 624 bytes del tramo
 * EvalIterativo -> AplicarBuiltin, y esta sonda es justo el instrumento
 * para comprobar si la optimizacion funciona.
 *
 * PARA REACTIVARLA hacen falta cinco cosas, todas en decisiones 9.5/9.6:
 *   1. anadir cstack_sonda.o a REPL_OBJS y a PARSER/EVAL/GC_TEST_OBJS,
 *      mas su regla de compilacion, en el Makefile;
 *   2. extern void cstack_marcar_punto(void); y la llamada DESPUES del
 *      guard en entrar_nivel() (parser.c), PrintExpr (printer.c) y la
 *      reentrada de EvalIterativo (eval_iterativo.c);
 *   3. lo mismo con cstack_marcar_builtin() a la entrada de
 *      AplicarBuiltin (eval.c);
 *   4. guardar en main() la direccion de una local en cstack_tope_main;
 *   5. los comandos CSTACKPEAK y CSTACKRESET en commands.c/h y su rama
 *      en atender_comando() de main.c.
 * ========================================================================= */

#include <stdint.h>

/* =========================================================================
 * PRUEBA TEMPORAL -- MEDICION DE cstack (2 nov 2026). FICHERO DESECHABLE.
 * =========================================================================
 * Replica de la tecnica de Math65 (su decisiones.md 3.87): tomar la
 * DIRECCION de una variable local en los puntos de reentrada recursiva y
 * quedarse con la mas baja vista, porque el cstack de Calypsi crece hacia
 * direcciones BAJAS. SOLO LEE direcciones -- no escribe en memoria, asi
 * que no puede repetir el bug de corrupcion de la tecnica de marca de
 * agua que Math65 retiro en su 3.83.
 *
 * POR QUE UN FICHERO PROPIO Y NO main.c, que es donde lo puso Math65:
 * aqui los puntos instrumentados viven en parser.o, printer.o y
 * eval_iterativo.o, y esos tres los enlazan TAMBIEN los arneses de
 * prueba, que no llevan main.o. Dejar la funcion en main.c habria dejado
 * mylisp65_parser_test.prg, _eval_test.prg y _gc_test.prg sin resolver el
 * simbolo. Es el mismo cierre transitivo que ya costo una ronda de
 * compilacion en la Etapa 6 con DoLoad.
 *
 * UNA DIFERENCIA con Math65, deliberada: alli los bytes usados se
 * calculaban restando la direccion de fin de cstack sacada del .lst de
 * ESE build exacto, y esa direccion se mueve con cada cambio de codigo.
 * Aqui main() guarda ademas la direccion de una local suya como
 * referencia, asi que CSTACKPEAK imprime los dos numeros y la resta: la
 * medicion es autocontenida. Los valores crudos se imprimen igual, para
 * poder cuadrarlos con el mapa.
 *
 * TODO ESTE FICHERO SE BORRA cuando el numero este decidido, junto con
 * las cuatro llamadas y el comando CSTACKPEAK -- igual que hizo Math65 en
 * su 3.90. Por eso no hay cstack_sonda.h: cada .c que lo usa declara su
 * propio extern local y al retirarlo no queda rastro en ninguna cabecera.
 * ========================================================================= */

uint16_t cstack_punto_mas_bajo = 0xffffu;
uint16_t cstack_tope_main = 0;

void cstack_marcar_punto(void) {
    volatile char sonda;
    uint16_t aqui = (uint16_t)(unsigned long)&sonda;
    if (aqui < cstack_punto_mas_bajo) {
        cstack_punto_mas_bajo = aqui;
    }
}

/* -------------------------------------------------------------------------
 * SEGUNDA SONDA: descomponer los 713 bytes por nivel.
 *
 * El ciclo de reentrada es
 *     EvalIterativo -> AplicarBuiltin -> Eval -> EvalIterativo
 * y los 713 son la suma de TODOS los marcos del ciclo. Marcando tambien a
 * la entrada de AplicarBuiltin se parte el nivel en dos tramos y se ve
 * cual se lleva los bytes. Importa porque AplicarBuiltin tiene 336 bytes
 * de buferes de cadena en ramas distintas (texto[64], nombre[16] y dos
 * pares sa[64]/sb[64]); si Calypsi no solapa bloques disjuntos, se pueden
 * sacar a estaticos compartidos y el coste por nivel se desploma.
 * HIPOTESIS A MEDIR, no dada por buena: no existe opcion del compilador
 * que informe del tamano de marco por funcion (buscada en doc/html).
 * ------------------------------------------------------------------- */
uint16_t cstack_min_builtin = 0xffffu;

void cstack_marcar_builtin(void) {
    volatile char sonda;
    uint16_t aqui = (uint16_t)(unsigned long)&sonda;
    if (aqui < cstack_min_builtin) {
        cstack_min_builtin = aqui;
    }
}
