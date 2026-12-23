#include <stdio.h>
#include "petscii_display.h"
#include "errores.h"
#include "heap_ops.h"
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "eval.h"
#include "pila_tareas.h"
#include "gc.h"
#include "numprint.h"
#include "input.h"
#include "colors.h"

/* =========================================================================
 * MyLISP65 - Arnes del recolector de basura (Etapa 5)
 * =========================================================================
 * Lo que hay que demostrar aqui no es "el GC recupera celdas" -- eso ya
 * funcionaba en el Next. Es que el MARCADO ITERATIVO aguanta las dos
 * formas de dato que habrian matado a la version recursiva en esta
 * maquina: listas LARGAS (recursion por CDR) y estructuras ANIDADAS
 * (recursion por CAR). Con 84 marcos de pila de C medidos, la version
 * del Next se habria colgado con unas decenas de elementos.
 * ========================================================================= */

#pragma require __preserve_zp

static int n_casos = 0;

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN para seguir]\n");
    leer_linea(basura, 2);
}

static CellIdx evaluar(const char *texto) {
    CellIdx raiz;
    parser_init();
    ErrorFlag = 0;
    EvalError = 0;
    SetLine(texto);
    NextToken();
    if (LastType == TOK_EOF) return NIL_CELL;
    raiz = ParseExpr();
    if (ErrorFlag) return NIL_CELL;
    return Eval(raiz, GlobalEnv);
}

static void caso(const char *texto, const char *esperado) {
    CellIdx valor;
    n_casos++;
    fputs_ascii(texto);
    fputs_ascii(" => ");
    valor = evaluar(texto);
    if (EvalError)      fputs_ascii("<error de eval>");
    else if (!EsVoid(valor)) PrintExpr(valor);
    fputs_ascii("   [");
    fputs_ascii(esperado);
    fputs_ascii("]\n");
    INK(COLOR_ENTRADA);
}

static void estado(const char *etiqueta) {
    fputs_ascii(etiqueta);
    fputs_ascii(" vivas=");
    print_udec((unsigned long)HeapNextFree() - (unsigned long)HeapFreeCount());
    fputs_ascii("  libres=");
    print_udec((unsigned long)HeapFreeCount());
    fputs_ascii("  ocupacion=");
    print_dec(LiveUsagePercent());
    fputs_ascii("%  strings=");
    print_udec((unsigned long)nstrs);
    putchar('\n');
}

int main(void) {
    mega65_set_lowercase_charset();
    fputs_ascii("MyLISP65 - recolector de basura (Etapa 5)\n\n");

    heap_ops_init();
    parser_init();
    eval_init();

    /* ---- 1: recuperar basura pura ---- */
    fputs_ascii("-- 1. basura pura --\n");
    estado("antes de generar:");
    caso("(DEFUN RANGO (N) (IF (= N 0) NIL (CONS N (RANGO (- N 1)))))", "RANGO");
    caso("(CAR (RANGO 200))", "200");   /* la lista entera queda huerfana */
    caso("(CAR (RANGO 200))", "200");
    estado("tras generar:  ");
    CollectGarbage(T_CELL, GlobalEnv);
    estado("tras recolectar:");
    fputs_ascii("profundidad de la pila de marcado: ");
    print_udec((unsigned long)GCProfundidadMaxima);
    putchar('\n');

    pausa();

    /* ---- 2: LO QUE MATABA A LA VERSION RECURSIVA ----
     * Una lista de 300 elementos VIVA en el momento del GC. La MarkCell
     * del Next recursaba una vez por elemento; con 84 marcos de techo,
     * esto la habria colgado sin aviso. */
    fputs_ascii("-- 2. lista LARGA viva durante el GC (recursion por CDR) --\n");
    caso("(DEFINE LARGA (RANGO 300))", "LARGA");
    caso("(CAR LARGA)", "300");
    CollectGarbage(T_CELL, GlobalEnv);
    estado("tras recolectar:");
    fputs_ascii("profundidad de la pila de marcado: ");
    print_udec((unsigned long)GCProfundidadMaxima);
    putchar('\n');
    caso("(CAR LARGA)", "300");
    caso("(EQUAL LARGA (RANGO 300))", "T");

    pausa();

    /* ---- 3: estructura ANIDADA viva (recursion por CAR) ----
     * (ANIDA 100) construye ((((...)))) de 100 niveles. Es la otra
     * direccion de recursion, la que el bucle sobre CDR no cubriria. */
    fputs_ascii("-- 3. estructura ANIDADA viva durante el GC (recursion por CAR) --\n");
    caso("(DEFUN ANIDA (N) (IF (= N 0) NIL (CONS (ANIDA (- N 1)) NIL)))", "ANIDA");
    caso("(DEFINE HONDA (ANIDA 100))", "HONDA");
    CollectGarbage(T_CELL, GlobalEnv);
    estado("tras recolectar:");
    fputs_ascii("profundidad de la pila de marcado: ");
    print_udec((unsigned long)GCProfundidadMaxima);
    putchar('\n');
    caso("(EQUAL HONDA (ANIDA 100))", "T");

    pausa();

    /* ---- 4: (CLEAN) desde DENTRO de una evaluacion ----
     * El Next tuvo que PROHIBIR esto (manual 11.2): con MarkCell
     * recursiva, disparar el GC en un contexto de C mas anidado se
     * colgaba. Su v1.0 quito la guardia asumiendo el riesgo. Aqui debe
     * funcionar sin mas, porque el marcado ya no usa la pila de C. */
    fputs_ascii("-- 4. (CLEAN) anidado dentro de una evaluacion --\n");
    caso("(PROGN (CLEAN) 42)", "42");
    caso("(CAR LARGA)", "300");

    /* ---- 5: strtab se compacta ---- */
    fputs_ascii("-- 5. compactacion de la tabla de textos --\n");
    caso("(STRCAT (QUOTE AB) (QUOTE CD))", "\"ABCD\"");
    caso("(STRCAT (QUOTE EF) (QUOTE GH))", "\"EFGH\"");
    estado("con textos huerfanos:");
    CollectGarbage(T_CELL, GlobalEnv);
    estado("tras recolectar: ");

    /* ---- 6: el umbral ---- */
    fputs_ascii("-- 6. umbral de disparo --\n");
    fputs_ascii("DeberiaDispararseGC(80) ahora = ");
    print_udec((unsigned long)DeberiaDispararseGC(80));
    fputs_ascii("   (0 = no hace falta)\n");

    putchar('\n');
    fputs_ascii("casos ejecutados: ");
    print_udec((unsigned long)n_casos);
    putchar('\n');
    return 0;
}
