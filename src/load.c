#include <stddef.h>
#include <string.h>
#include "consola.h"
#include "load.h"
#include "fileio.h"
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "petscii_display.h"
#include "heap_ops.h"
#include "eval.h"
#include "entrada_multilinea.h"
#include "messages.h"
#include "colors.h"
#include "errores.h"
#include "gc.h"

/* Mayusculas: politica de ESTE fichero, no de fileio.c.
 *
 * El directorio de un D81 guarda los nombres en PETSCII mayuscula, cuyos
 * bytes coinciden con los de ASCII mayuscula ($41-$5A) -- por eso
 * fileio.c manda el nombre sin traducir (fileio.h). Pero el lexer NO
 * toca el contenido de una cadena: (LOAD "cas.lsp") llega en minusculas
 * tal como se tecleo, y no encontraria nada.
 *
 * Decision de Dani (5 sep 2026): pasar SIEMPRE a mayusculas, sin
 * reintentos. Se pierde poder abrir un nombre con minusculas de verdad,
 * que en un directorio D81 no es representable de todos modos; y se gana
 * que (LOAD "cas.lsp") y (LOAD "CAS.LSP") sean la misma cosa.
 */
static void a_mayusculas(const char *origen, char *destino, int max) {
    int i = 0;
    while (origen[i] != '\0' && i < max - 1) {
        char c = origen[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 32);
        }
        destino[i] = c;
        i++;
    }
    destino[i] = '\0';
}

/* Sin extension se prueba primero NOMBRE.LSP (como SAVE y RESTORE con .MLS)
 * y, si no esta, el nombre tal cual; la misma regla que MyLISP128. 'nombre'
 * queda con el que se ha abierto; si no se abre ninguno, con .LSP, que es el
 * que se dice que falta. */
static int abrir_fuente(char *nombre) {
    unsigned int n = strlen(nombre);

    if (strchr(nombre, '.') == NULL && n > 0 && n + 4 <= 16) {
        strcpy(nombre + n, ".LSP");
        if (fichero_abrir(nombre, FICHERO_DISPOSITIVO_D81)) return 1;
        nombre[n] = '\0';
        if (fichero_abrir(nombre, FICHERO_DISPOSITIVO_D81)) return 1;
        nombre[n] = '.';
        return 0;
    }
    return fichero_abrir(nombre, FICHERO_DISPOSITIVO_D81);
}

/* Guard de LOAD anidado. CAS.LSP no hace ninguno (comprobado con grep
 * antes de escribir esto), pero un fichero que lo hiciera corromperia
 * dos cosas a la vez, en silencio:
 *
 *   1. Los buffers de entrada_multilinea.c son UNO solo para todo el
 *      proyecto. Su comentario justifica que sea seguro porque LOAD y el
 *      REPL nunca acumulan a la vez -- cierto para UN nivel, falso para
 *      dos.
 *   2. fileio.c mantiene UN fichero abierto a la vez (fileio.h). El LOAD
 *      interior cerraria el fichero del exterior al abrir el suyo.
 *
 * Mejor un error visible que una corrupcion silenciosa. */
static int cargando = 0;

/* El modulo compartido avisa cuando una linea (o el acumulado) pasa de
 * MAXLEN y se descarta. El load.c del Next NO comprobaba esto en
 * absoluto -- bug latente heredado de un strcpy/strcat sin proteccion;
 * aqui solo hay que informar, la comprobacion ya la hace el modulo. */
static void reportar_error_largo(void) {
    mostrar_error(MSG_EXPRESION_LARGA);
}

void DoLoad(const char *nombre) {
    char nombre_disco[MAXSTRLEN + 1];
    CellIdx raiz, valor;
    int evalErrorAntes = EvalError, errorFlagAntes = ErrorFlag;

    if (cargando) {
        mostrar_error(MSG_LOAD_ANIDADO);
        return;
    }

    a_mayusculas(nombre, nombre_disco, MAXSTRLEN + 1);

    if (!abrir_fuente(nombre_disco)) {
        mostrar_error_dato(MSG_FICHERO_NO_ENCONTRADO, nombre_disco);
        return;
    }

    cargando = 1;

    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_CARGANDO);
    fputs_ascii(nombre_disco);
    con_putchar('\n');
    INK(COLOR_ENTRADA);

    /* El bucle es el del REPL (main.c), no el del Next, y a proposito:
     * el del Next no llamaba a parser_init() ni comprobaba el texto
     * sobrante. Las dos cosas hacen mas falta aqui que en el REPL --
     * ver los comentarios de cada una mas abajo.
     *
     * NULL en es_salida: "BYE" dentro de un fichero es texto, no una
     * orden de salir. NULL en anunciar: LOAD no pinta prompt. Ese
     * reparto por callbacks ya estaba resuelto en el Next y se hereda
     * tal cual (entrada_multilinea.h). */
    while (LeerExpresionCompleta(fichero_leer_linea, NULL, NULL,
                                 reportar_error_largo) == 1) {

        /* parser_init() por expresion, no una vez al empezar: pone a
         * cero el contador de profundidad ademas de internar QUOTE. Una
         * expresion abortada a medias por un error lexico lo deja
         * descuadrado (parser.h), y un fichero encadena cientos de
         * expresiones seguidas -- si la 3 falla, el contador arrastrado
         * haria saltar el limite de profundidad en la 200 sin motivo.
         * En el REPL esto es higiene; aqui es necesario. */
        parser_init();
        ErrorFlag = 0;
        NextToken();
        if (LastType == TOK_EOF) {
            continue;   /* linea vacia o solo comentario */
        }

        raiz = ParseExpr();

        if (HeapError) break;       /* tabla o heap llenos al leer */

        if (ErrorFlag) {
            /* El mensaje concreto ya lo mostro el lexer o el parser. Un
             * error NO aborta la carga: el resto del fichero se sigue
             * leyendo, igual que un error no termina la sesion del
             * REPL. */
            INK(COLOR_ENTRADA);
            continue;
        }

        if (LastType != TOK_EOF) {
            /* Sobraba texto detras de la expresion. El Next lo IGNORABA
             * en silencio, que en un fichero es peor que en el teclado:
             * se perderia codigo sin que nadie se entere. Medido antes
             * de activarlo: CAS.LSP no tiene NI UNA linea con dos
             * expresiones de nivel 0, asi que esta comprobacion no
             * rechaza nada valido de ese fichero. */
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            continue;
        }

        EvalError = 0;
        valor = Eval(raiz, GlobalEnv);

        if (!EvalError && !HeapError) {
            /* Se imprime el resultado de cada expresion, como el Next
             * (decision de Dani): en una maquina lenta es la unica senal
             * de progreso, y hace visible donde se atasca una carga.
             * EsVoid filtra DISPLAY/NEWLINE y el grupo STATUS/CLEAN/NEW,
             * que ya han impreso ellos. */
            if (!EsVoid(valor)) {
                INK(COLOR_RESULTADO);
                PrintExpr(valor);
                con_putchar('\n');
                INK(COLOR_ENTRADA);
            }
        }
        INK(COLOR_ENTRADA);

#ifndef SIN_GC
        /* Umbral 80, el MISMO que el REPL (decision de Dani). El Next
         * usaba 85 aqui "porque cuesta un poco mas, contexto de C mas
         * anidado" -- ese motivo lo disolvio el evaluador iterativo de
         * la Etapa 3a: con la pila de tareas en Attic RAM la
         * profundidad de C es plana, recolectar dentro de LOAD no
         * cuesta mas que en el REPL. Arrastrar el 85 seria arrastrar un
         * numero cuya justificacion ya no es cierta. */
        if (DeberiaDispararseGC(80)) {
            CollectGarbage(T_CELL, GlobalEnv);
        }
#endif

        /* Memoria agotada: aborta la carga; avisa el REPL. */
        if (HeapError) break;
    }

    /* Fin de fichero con una expresion a medias: no se evalua, pero se dice.
       Con la memoria agotada la carga se corto antes: no aplica. */
    if (!HeapError && parentesis_abiertos) mostrar_error(MSG_EXPRESION_INCOMPLETA);

    fichero_cerrar();
    cargando = 0;

    /* El ultimo error del fichero ya se mostro: no debe abortar la
       expresion que llamo a LOAD. La memoria agotada si sigue subiendo. */
    if (!HeapError) {
        EvalError = evalErrorAntes;
        ErrorFlag = errorFlagAntes;
    }

    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_CARGA_COMPLETADA);
    con_putchar('\n');
    INK(COLOR_ENTRADA);
}
