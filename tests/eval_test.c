#include <stdio.h>
#include "petscii_display.h"
#include "heap_ops.h"
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "eval.h"
#include "eval_iterativo.h"
#include "pila_tareas.h"
#include "numprint.h"
#include "input.h"
#include "colors.h"

/* =========================================================================
 * MyLISP65 - Arnes del evaluador iterativo (Etapa 3a)
 * =========================================================================
 * UN SOLO FICHERO, sin el desdoble ops/test de los arneses anteriores.
 * Ese desdoble existia porque unos literales llevaban el flag PETSCII y
 * otros no; retirado el flag (decisiones 3.11), la separacion ya no
 * aporta nada -- todos los literales son ASCII real y se imprimen con
 * fputs_ascii(). Es la primera simplificacion concreta que paga el
 * cambio de regla.
 *
 * Se compila con -DSIN_LOAD y -DSIN_GC: LOAD llega en la Etapa 6 y el
 * recolector en la 5. SIN_LOAD es el propio interruptor del original
 * (eval_iterativo.c lo trae de fabrica); SIN_GC es nuevo.
 * ========================================================================= */

#pragma require __preserve_zp

static int todo_bien = 1;
static int n_casos = 0;

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN para seguir]\n", stdout);
    leer_linea(basura, 2);
}

/* Evalua una linea completa y muestra "entrada => resultado [esperado]".
 * La comprobacion es visual, en la misma fila, igual que en el arnes del
 * parser: comparar dos columnas contiguas es mas rapido y mas fiable que
 * consultar una tabla en otro sitio. */
static void caso(const char *texto, const char *esperado) {
    CellIdx raiz, valor;

    n_casos++;
    fputs_ascii(texto, stdout);
    fputs_ascii(" => ", stdout);

    parser_init();
    ErrorFlag = 0;
    EvalError = 0;
    SetLine(texto);
    NextToken();
    raiz = ParseExpr();

    if (ErrorFlag) {
        fputs_ascii("<error de parseo>", stdout);
        todo_bien = 0;
    } else {
        valor = Eval(raiz, GlobalEnv);
        if (EvalError) {
            fputs_ascii("<error de eval>", stdout);
        } else if (!EsVoid(valor)) {
            PrintExpr(valor);
        }
    }

    fputs_ascii("   [", stdout);
    fputs_ascii(esperado, stdout);
    fputs_ascii("]\n", stdout);
    INK(COLOR_ENTRADA);
}

int main(void) {
    mega65_set_lowercase_charset();
    fputs_ascii("MyLISP65 - evaluador iterativo (Etapa 3a)\n\n", stdout);

    heap_ops_init();
    parser_init();
    eval_init();

    fputs_ascii("-- aritmetica exacta --\n", stdout);
    caso("(+ 1 2)",        "3");
    caso("(- 5 3)",        "2");
    caso("(* 6 7)",        "42");
    caso("(/ 10 2)",       "5");
    caso("(/ 10 3)",       "10/3");
    caso("(/ 4 6)",        "2/3");
    caso("(+ 1 2.5)",      "3.5000");
    caso("(DIV 10 3)",     "3");
    caso("(MOD 10 3)",     "1");
    caso("(- 7)",          "-7");
    caso("(+)",            "0");
    caso("(*)",            "1");
    caso("(/ 1 0)",        "<error de eval>");

    pausa();

    fputs_ascii("-- comparadores e igualdad --\n", stdout);
    caso("(= 3 3.0)",      "T");
    caso("(EQUAL 3 3.0)",  "NIL");
    caso("(EQUAL 1/2 1/2)","T");
    caso("(EQ (QUOTE X) (QUOTE X))", "T");
    caso("(< 2 3)",        "T");
    caso("(>= 3 3)",       "T");

    fputs_ascii("-- listas y predicados --\n", stdout);
    caso("(QUOTE (1 2 3))",       "(1 2 3)");
    caso("(CAR (QUOTE (1 2 3)))", "1");
    caso("(CDR (QUOTE (1 2 3)))", "(2 3)");
    caso("(CONS 1 (QUOTE (2)))",  "(1 2)");
    caso("(LIST 1 2 3)",          "(1 2 3)");
    caso("(APPEND (QUOTE (1 2)) (QUOTE (3)))", "(1 2 3)");
    caso("(NULL NIL)",            "T");
    caso("(ATOM 5)",              "T");
    caso("(NUMBERP 1/2)",         "T");
    caso("(SYMBOLP (QUOTE X))",   "T");
    caso("(LISTP (QUOTE (1)))",   "T");

    pausa();

    fputs_ascii("-- formas especiales --\n", stdout);
    caso("(IF T 1 2)",              "1");
    caso("(IF NIL 1 2)",            "2");
    caso("(IF NIL 1)",              "NIL");
    caso("(COND (NIL 1) (T 2))",    "2");
    caso("(AND 1 2 3)",             "3");
    caso("(AND 1 NIL 3)",           "NIL");
    caso("(OR NIL 2)",              "2");
    caso("(PROGN 1 2 3)",           "3");
    caso("(LET ((X 1) (Y 2)) (+ X Y))", "3");

    fputs_ascii("-- definiciones y clausuras --\n", stdout);
    caso("(DEFINE A 10)",           "A");
    caso("A",                       "10");
    caso("(DEFUN DOBLE (X) (* X 2))", "DOBLE");
    caso("(DOBLE 21)",              "42");
    caso("(DEFINE SUMADOR (LAMBDA (N) (LAMBDA (X) (+ X N))))", "SUMADOR");
    caso("(DEFINE SUMA5 (SUMADOR 5))", "SUMA5");
    caso("(SUMA5 10)",              "15");

    pausa();

    /* ---- LA prueba de la etapa ----
     * El evaluador recursivo del Next se colgaba entre 6 y 13 niveles de
     * recursion de usuario. El iterativo llego a ~1150. Aqui el techo de
     * la pila hardware del 6502 es aun mas bajo (84 marcos de C, medido
     * en decisiones 3.10), asi que si (CUENTA 500) funciona queda
     * demostrado que la profundidad de un programa LISP NO pasa por la
     * pila de la CPU -- que es la tesis entera del port. */
    fputs_ascii("-- recursion de usuario profunda --\n", stdout);
    caso("(DEFUN CUENTA (N) (IF (= N 0) 0 (+ 1 (CUENTA (- N 1)))))", "CUENTA");
    caso("(CUENTA 10)",   "10");
    caso("(CUENTA 100)",  "100");
    caso("(CUENTA 500)",  "500");
    caso("(DEFUN FACT (N) (IF (= N 0) 1 (* N (FACT (- N 1)))))", "FACT");
    caso("(FACT 10)",     "3628800");

    fputs_ascii("profundidad maxima de la pila de tareas: ", stdout);
    print_udec((unsigned long)PilaTareasProfundidadMaxima);
    putchar('\n');

    /* ---- listas LARGAS: las dos reescrituras iterativas ----
     * AppendLists y EqualStruct recursaban un nivel de C POR ELEMENTO en
     * el Next. Con el techo de 84 marcos medido, cualquiera de estos
     * casos habria colgado la maquina antes de la reescritura. RANGO se
     * construye con recursion LISP (que vive en la pila de tareas, no en
     * la de la CPU), asi que la lista larga no pasa por el parser ni por
     * su guard de profundidad. */
    fputs_ascii("-- listas largas (APPEND y EQUAL iterativos) --\n", stdout);
    caso("(DEFUN RANGO (N) (IF (= N 0) NIL (CONS N (RANGO (- N 1)))))", "RANGO");
    caso("(CAR (RANGO 100))",                        "100");
    caso("(EQUAL (RANGO 100) (RANGO 100))",          "T");
    caso("(EQUAL (RANGO 100) (RANGO 99))",           "NIL");
    caso("(CAR (APPEND (RANGO 100) (QUOTE (0))))",   "100");
    caso("(EQUAL (APPEND (RANGO 100) NIL) (RANGO 100))", "T");

    fputs_ascii("-- orden superior con simbolo citado --\n", stdout);
    caso("(DEFUN APLICA (F V) (F V))", "APLICA");
    caso("(APLICA (QUOTE DOBLE) 4)",   "8");

    fputs_ascii("-- estado --\n", stdout);
    caso("(STATUS)", "(tres lineas de tablas)");
    caso("(CLEAN)",  "(aviso: no disponible aun)");

    putchar('\n');
    fputs_ascii("casos ejecutados: ", stdout);
    print_udec((unsigned long)n_casos);
    putchar('\n');
    if (todo_bien) {
        fputs_ascii("sin errores de parseo\n", stdout);
    } else {
        fputs_ascii("HUBO ERRORES DE PARSEO -- revisar arriba\n", stdout);
    }
    return 0;
}
