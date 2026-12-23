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

#include "lexer.h"
#include "parser.h"
#include "racional.h"
#include "messages.h"
#include "colors.h"
#include "petscii_display.h"
#include "errores.h"

/* Compilado SIN --string-literals=shifted-petscii (ver Makefile): es
 * logica de mecanismo. No tiene ni un literal de texto propio -- los
 * mensajes vienen de messages_*.c, que SI llevan el flag, por eso se
 * imprimen con fputs_ascii() y no con fputs_ascii(, stdout). El unico dato ASCII de
 * tiempo de ejecucion que imprime es LastText (el token que fallo), y
 * ese si va por fputs_ascii(, stdout). */

unsigned int SYM_QUOTE;

int ParserProfundidadMaxima = 0;

/* Pico de TODA la sesion. Existe porque ParserProfundidadMaxima se pone a
 * cero en parser_init(), que el REPL y LOAD llaman UNA VEZ POR EXPRESION:
 * ese contador vale para el arnes de calibracion (que mide una expresion
 * concreta) pero en (STATUS) mostraba la profundidad de la ULTIMA linea
 * tecleada, no un maximo. Con "(status)" recien escrito salia siempre 2,
 * daba igual lo que se hubiera cargado antes. Ver decisiones 8.5. */
int ParserPicoSesion = 0;
int ParserTope = PROFUNDIDAD_MAXIMA;

static int profundidad = 0;

void parser_init(void) {
    SYM_QUOTE = InternSym("QUOTE");
    profundidad = 0;
    ParserProfundidadMaxima = 0;
    /* ParserPicoSesion NO se toca aqui: se llama una vez por expresion.
     * Lo reinicia parser_reset_pico(), que solo usa (NEW). */
}

/* Pone a cero el pico de sesion. Lo llama EvalNew() -- (NEW) rearranca el
 * interprete entero, asi que las medidas de la sesion anterior ya no
 * describen nada. */
void parser_reset_pico(void) {
    ParserPicoSesion = 0;
}

/* Un solo sitio donde se anuncia "demasiado anidado", para que el
 * mensaje y el ErrorFlag no puedan quedar descoordinados entre las dos
 * funciones que pueden dispararlo. */
static void error_anidamiento(void) {
    mostrar_error(MSG_DEMASIADO_ANIDADO);
    ErrorFlag = 1;
}

/* Entrar/salir de un nivel de recursion. Devuelve 0 si se ha pasado del
 * tope (y entonces NO cuenta el nivel, para que el decremento del
 * llamante siga cuadrando). */


static int entrar_nivel(void) {
    if (profundidad >= ParserTope) {
        error_anidamiento();
        return 0;
    }
    profundidad++;
    if (profundidad > ParserProfundidadMaxima) {
        ParserProfundidadMaxima = profundidad;
        if (profundidad > ParserPicoSesion) {
            ParserPicoSesion = profundidad;
        }
    }
    return 1;
}

static void salir_nivel(void) {
    profundidad--;
}

CellIdx ParseExpr(void) {
    CellIdx inner, quoted, result;

    switch (LastType) {
        case TOK_LPAREN:
            NextToken();
            /* ESTE es el camino por el que se BAJA al anidamiento. La
             * primera version del guard no contaba aqui y por eso no
             * protegia nada: el descenso entero ocurria antes de que el
             * contador se tocase (ver decisiones 3.5). */
            if (!entrar_nivel()) return NIL_CELL;
            inner = ParseList();
            salir_nivel();
            if (LastType == TOK_RPAREN) NextToken();
            return inner;

        case TOK_QUOTE:
            /* 'x se expande a (QUOTE x), y ParseExpr se llama a si
             * misma sin pasar por ParseList -- por eso este camino
             * necesita su propia cuenta. Con comillas encadenadas
             * (''''x) seria la unica via de recursion pura de
             * ParseExpr. */
            NextToken();
            if (!entrar_nivel()) return NIL_CELL;
            quoted = ParseExpr();
            salir_nivel();
            return Cons(MakeSym(SYM_QUOTE), Cons(quoted, NIL_CELL));

        case TOK_SYMBOL:
            result = MakeSym(InternSym(LastText));
            NextToken();
            return result;

        case TOK_INT:
            result = MakeInt(LastInt);
            NextToken();
            return result;

        case TOK_RAT:
            /* MakeRacional y no MakeRat: normaliza y colapsa, asi que
               4/8 se guarda ya como 1/2 y 6/3 como el entero 2. Una sola
               representacion por valor -- ver racional.h. */
            result = MakeRacional(LastRatNum, LastRatDen);
            NextToken();
            return result;

#ifndef MYLISP_SIN_FLOTANTES
        case TOK_FLOAT:
            result = MakeFloat(LastFloat);
            NextToken();
            return result;
#endif

        case TOK_STRING:
            result = MakeString(LastText);
            NextToken();
            return result;

        case TOK_ERROR:
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            ErrorFlag = 1;
            NextToken();   /* avanzar para no quedarse bloqueado en el mismo token */
            return NIL_CELL;

        default:
            return NIL_CELL;
    }
}

CellIdx ParseList(void) {
    CellIdx cabeza, cola, elem, nueva;

    /* Los elementos se recorren en un BUCLE, no recursando: una lista de
     * 200 elementos cuesta un nivel de recursion, no 200. Lo que sube la
     * profundidad es el ANIDAMIENTO. La lista se construye por la cola
     * (cabeza/cola + SetCdr): sin recursion no hay "resto" ya construido
     * al que pegar un Cons por delante.
     *
     * El GC no puede dispararse mientras se construye: solo corre ENTRE
     * expresiones (main.c, load.c), asi que la lista a medias no necesita
     * ser raiz de nada.
     *
     * Cada ParseExpr() se envuelve en su propio entrar_nivel()/
     * salir_nivel(): es la "bajada de ParseExpr" que ya contaba la
     * version recursiva. Los returns tempranos devuelven lo construido
     * hasta ahi; ErrorFlag ya esta puesto y la expresion se descarta. */
    cabeza = NIL_CELL;
    cola   = NIL_CELL;

    while (LastType != TOK_RPAREN) {
        if (LastType == TOK_EOF || ErrorFlag) {
            if (LastType == TOK_EOF && !ErrorFlag) {
                mostrar_error(MSG_EXPRESION_INCOMPLETA);
                ErrorFlag = 1;
            }
            return cabeza;
        }

        if (!entrar_nivel()) {
            return cabeza;
        }
        elem = ParseExpr();
        salir_nivel();

        nueva = Cons(elem, NIL_CELL);
        if (HeapError) {
            return cabeza;       /* Cons devolvio NIL: no enlazar */
        }
        if (cabeza == NIL_CELL) {
            cabeza = nueva;      /* NIL es la celda 0: nunca es una cons */
        } else {
            SetCdr(cola, nueva);
        }
        cola = nueva;
    }
    return cabeza;
}

int ContarParentesis(const char *s) {
    /* locales `static`, igual que en el original. En z88dk eso ahorraba
     * bytes porque el Z80 direcciona mal relativo a SP (tecnica Z8 de
     * TECNICAS_VFORTH_LEVEL9.md); en Calypsi NO esta medido si sigue
     * compensando -- el propio documento de lecciones avisa de que no
     * se traslade a ciegas (seccion 7.2). Se deja como estaba porque es
     * la opcion fiel y es SEGURA (esta funcion no es reentrante: no se
     * llama a si misma ni forma parte de ningun ciclo). Medir static vs
     * automatica es trabajo de la Etapa 8, con el .lst delante. */
    static int count;
    static int en_string;

    count = 0;
    en_string = 0;
    while (*s) {
        char c = *s;
        if (c == ';' && !en_string) break;
        if (c == '"') { en_string = !en_string; s++; continue; }
        if (!en_string) {
            if (c == '(') count++;
            else if (c == ')') count--;
        }
        s++;
    }
    return count;
}
