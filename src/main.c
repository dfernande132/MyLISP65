#include "consola.h"
#include <stdint.h>
#include "petscii_display.h"
#include "errores.h"
#include "inicio.h"
#include "colors.h"
#include "commands.h"
#include "messages.h"
#include "input.h"
#include "numprint.h"
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "heap_ops.h"
#include "eval.h"
#include "entrada_multilinea.h"
#include "help.h"
#ifndef SIN_GC
#include "gc.h"
#endif

/* =========================================================================
 * MyLISP65 - REPL (Etapa 4)
 * =========================================================================
 * Este fichero es el equivalente de repl.c en MyLISP_Next. No se llama
 * repl.c porque en el Next repl.c ERA main(), y aqui main.c ya existia
 * desde la Etapa 0 con la capa de arranque (charset, banner, teclado).
 * Mismo criterio que siguio Math65: su main.c tambien empezo siendo un
 * esqueleto y se convirtio en el REPL de verdad al llegar su Etapa 2.
 *
 * Diferencias con repl.c del Next, todas obligadas por la maquina:
 *
 *   - configurar_pantalla() (modo tilemap 80x32 + fuente BBC via
 *     console_ioctl de z88dk) -> mostrar_inicio() + charset del MEGA65.
 *   - fgets(stdin) -> leer_linea() (input.c). fgets acaba en CHRIN, que
 *     activa el editor de pantalla completo de los CBM y deja borrar por
 *     encima del prompt (decisiones.md 3.9 de Math65).
 *   - La conversion PETSCII -> ASCII ocurre en el callback de lectura,
 *     que es LA frontera de entrada: a partir de ahi ningun modulo ve un
 *     byte que no sea ASCII real.
 *   - printf() -> fputs_ascii()/numprint, como en todo el proyecto.
 *   - Al salir, `return 0` en vez del `for(;;)` del Next: alli no habia
 *     donde volver, aqui se vuelve a BASIC (y por eso hace falta el
 *     #pragma de abajo).
 * ========================================================================= */

#pragma require __preserve_zp

/* -------------------------------------------------------------------------
 * petscii_input_to_ascii()
 * ---------------------------------------------------------------------
 * Frontera de ENTRADA. Tabla derivada MIDIENDO bytes reales del teclado
 * (decisiones.md 3.5 de Math65), no de como "deberia" ser PETSCII:
 *   - Tecla SIN Shift  -> byte 65-90    -> +32  (el usuario quiso minuscula)
 *   - Tecla CON Shift  -> byte 193-218  -> -128 (el usuario quiso mayuscula)
 *   - Todo lo demas (digitos, parentesis, comillas, operadores) ya
 *     coincide con ASCII y se deja intacto.
 * Verificado en la Etapa 0 con parentesis, comilla simple y comillas
 * dobles, que es lo que LISP usa en cada linea.
 * ------------------------------------------------------------------- */
static void petscii_input_to_ascii(char *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (c >= 65 && c <= 90) {
            buf[i] = (char)(c + 32);
        } else if (c >= 193 && c <= 218) {
            buf[i] = (char)(c - 128);
        }
    }
}

/* --- callbacks del modulo de entrada multilinea ---
 * Es el mismo reparto que en el Next: este fichero pone el lector de
 * teclado y el prompt, y LOAD (Etapa 6) pondra el lector de fichero y
 * NULL en el prompt. */

static int leer_teclado(char *destino, int max) {
    size_t n = leer_linea(destino, (size_t)max);
    petscii_input_to_ascii(destino, n);
    return 1;   /* el teclado nunca da EOF: siempre hay una linea mas */
}

static void anunciar_prompt(int continuando) {
    INK(COLOR_PROMPT);
    fputs_ascii(continuando ? MSG_PROMPT_CONTINUA : MSG_PROMPT_REPL);
    INK(COLOR_ENTRADA);
}

static void reportar_error_largo(void) {
    mostrar_error(MSG_EXPRESION_LARGA);
}

/* -------------------------------------------------------------------------
 * atender_comando(): las palabras que NO son expresiones LISP.
 *
 * Se la pasa a LeerExpresionCompleta(), que solo la consulta cuando el
 * acumulador esta vacio -- asi "BYE" o "HELP" a mitad de una expresion
 * multilinea son texto normal, no ordenes.
 *
 * Codigos: 0 no es comando, 1 salir, 2 atendido (ver
 * entrada_multilinea.h). La ACCION vive aqui, en el REPL, y no en
 * commands.c, que solo compara palabras.
 * ------------------------------------------------------------------- */
static int atender_comando(const char *linea) {
    if (es_comando_bye(linea)) {
        return 1;
    }
    if (es_comando_help(linea)) {
        help_mostrar();
        return 2;
    }
    return 0;
}

/* arranque_c000.s: repone la ROM de $C000 y vuelve a BASIC. No retorna. */
extern void salir_a_basic(void);

int main(void) {
    CellIdx raiz, valor;
    int r;

    mega65_set_lowercase_charset();
    mostrar_inicio();

    heap_ops_init();
    parser_init();
    eval_init();

    for (;;) {
        /* LeerExpresionCompleta acumula lineas hasta que los parentesis
         * balancean, pinta "> " o ".. " segun corresponda, y deja la
         * expresion lista en el lexer (SetLine). Devuelve -1 si la
         * linea era BYE con el acumulador vacio -- "BYE" a mitad de una
         * expresion multilinea es texto normal, no una orden de salir. */
        r = LeerExpresionCompleta(leer_teclado, atender_comando,
                                  anunciar_prompt, reportar_error_largo);
        if (r <= 0) break;

        /* parser_init() por expresion, no solo al arrancar: ademas de
         * internar QUOTE, pone a cero el contador de profundidad. Una
         * expresion abortada a medias por un error lexico puede dejarlo
         * descuadrado (parser.h). */
        parser_init();
        ErrorFlag = 0;
        NextToken();
        if (LastType == TOK_EOF) continue;   /* linea vacia */

        raiz = ParseExpr();

        if (ErrorFlag) {
            /* El mensaje concreto ya lo mostro el lexer o el parser --
             * aqui solo se restaura la tinta y se sigue. Un error NO
             * termina la sesion. */
            INK(COLOR_ENTRADA);
            continue;
        }

        if (LastType != TOK_EOF) {
            /* Sobraba texto despues de la expresion. LastText es dato
             * ASCII de tiempo de ejecucion -> fputs_ascii. */
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            continue;
        }

        EvalError = 0;
        valor = Eval(raiz, GlobalEnv);

        if (!EvalError) {
            /* EsVoid: DISPLAY/NEWLINE y el grupo STATUS/CLEAN/NEW/SYMBOLS
             * devuelven VOID porque ya han impreso ellos -- imprimir el
             * resultado ademas seria un doble eco. */
            if (!EsVoid(valor)) {
                INK(COLOR_RESULTADO);
                PrintExpr(valor);
                con_putchar('\n');
                INK(COLOR_ENTRADA);
            }
        }
        /* si EvalError esta activo, el mensaje especifico ya se mostro
         * dentro del evaluador -- no hace falta un aviso generico */
        INK(COLOR_ENTRADA);

#ifndef SIN_GC
        /* GC automatico y silencioso ENTRE iteraciones del REPL, nunca a
         * mitad de una evaluacion: aqui no queda nada vivo salvo lo que
         * cuelga de GlobalEnv. Umbral 80%, el mismo que MYLISP.pas.
         *
         * El gancho se deja puesto desde la Etapa 4 aunque el GC llegue
         * en la 5, para que activarlo sea quitar un #define y no volver
         * a tocar este fichero. Y hace falta de verdad: la bateria de la
         * Etapa 3a dejo el heap al 87% sin recolectar nada
         * (decisiones 4.11). */
        if (DeberiaDispararseGC(80)) {
            CollectGarbage(T_CELL, GlobalEnv);
        }
#endif

        if (HeapError) {
            mostrar_error(MSG_HEAP_AGOTADO);
            break;
        }
    }

    INK(COLOR_INSTRUC);
    con_putchar('\n');
    fputs_ascii(MSG_HASTA_PRONTO);
    con_putchar('\n');
    INK(COLOR_ENTRADA);
    salir_a_basic();
    return 0;
}
