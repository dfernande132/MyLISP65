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

#include <stdio.h>
#include "heap_ops.h"
#include "heap_test_ops.h"
#include "numprint.h"
#include "petscii_display.h"
#include "input.h"

/* =========================================================================
 * MyLISP65 - Arnes de prueba del heap (Etapa 1)
 * =========================================================================
 * Binario independiente (mylisp65_heap_test.prg). No toca mylisp65.prg
 * para nada -- mismo criterio de arneses aislados que Math65
 * (decisiones.md 3.14 de ese proyecto).
 *
 * Se compila CON --string-literals=shifted-petscii: es capa de
 * presentacion. Por eso NO contiene ni un literal que se use como dato
 * o para comparar -- todo eso vive en heap_test_ops.c. Ver la cabecera
 * de heap_test_ops.h para el porque completo.
 * ========================================================================= */

#pragma require __preserve_zp

static int todo_bien = 1;

static void ok_o_fallo(int condicion) {
    if (condicion) {
        fputs_ascii(" -> OK\n", stdout);
    } else {
        fputs_ascii(" -> FALLO\n", stdout);
        todo_bien = 0;
    }
}

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN para seguir]\n", stdout);
    leer_linea(basura, 2);
}

int main(void) {
    CellIdx a, b, c, par, rat, inner, clo, cadena, sim, reutilizada;
    CellIdx p1, p2, p3;
    unsigned int i1, i2, i_car, i_cdr;
    char texto[MAXSTRLEN + 1];
    long i;
    unsigned char tam;

    /* Mismo motivo que en parser_test.c (decisiones 3.5): sin esto el
     * arnes arranca con el banco de fuente de mayusculas+graficos y
     * todo lo que sale por fputs_ascii(, stdout) se ve con las mayusculas y
     * minusculas cambiadas. No afecta a NINGUNA comprobacion (todas
     * comparan ASCII contra ASCII), solo a lo que se lee en pantalla --
     * por eso los 13 casos pasaron igual sin ella. */
    mega65_set_lowercase_charset();

    fputs_ascii("MyLISP65 - prueba de heap (Etapa 1)\n\n", stdout);

    heap_ops_init();

    /* --- 1: tamano real de la celda y del float --- */
    tam = heap_tam_celda();
    fputs_ascii("sizeof(Cell) = ", stdout);
    print_udec((unsigned long)tam);
    ok_o_fallo(tam == 8);

    fputs_ascii("sizeof(float) = ", stdout);
    print_udec((unsigned long)sizeof(float));
    ok_o_fallo(sizeof(float) == 4);

    /* --- 2: estado tras heap_ops_init ---
     * NIL_CELL tiene que ser la celda 0 (no un centinela: una celda TNIL
     * real, ver heap_ops.h) y el heap debe haber entregado exactamente
     * una celda. */
    fputs_ascii("NIL_CELL = ", stdout);
    print_udec((unsigned long)NIL_CELL);
    ok_o_fallo(NIL_CELL == 0 && GetTag(NIL_CELL) == TNIL && HeapNextFree() == 1);

    /* --- 3: TINT, tres celdas independientes --- */
    a = MakeInt(111L);
    b = MakeInt(222L);
    c = MakeInt(-333L);
    fputs_ascii("TINT 111 / 222 / -333: indices ", stdout);
    print_udec((unsigned long)a); putchar(' ');
    print_udec((unsigned long)b); putchar(' ');
    print_udec((unsigned long)c);
    ok_o_fallo(a != b && b != c && a != c &&
               GetIntValue(a) == 111L && GetIntValue(b) == 222L &&
               GetIntValue(c) == -333L &&
               GetTag(a) == TINT);

    /* --- 4: TFLOAT ---
     * El cambio de sizeof(float) 6 -> 4 es la unica diferencia de
     * formato de celda entre el Next y este port. */
    a = MakeFloat(3.5f);
    fputs_ascii("TFLOAT 3.5 -> ", stdout);
    print_float_approx(GetFloatValue(a));
    ok_o_fallo(GetFloatValue(a) == 3.5f && GetTag(a) == TFLOAT);

    /* --- 5: TPAIR --- */
    b = MakeInt(7L);
    c = MakeInt(9L);
    par = Cons(b, c);
    fputs_ascii("TPAIR (7 . 9): car/cdr ", stdout);
    print_dec(GetIntValue(GetCar(par))); putchar(' ');
    print_dec(GetIntValue(GetCdr(par)));
    ok_o_fallo(GetTag(par) == TPAIR &&
               GetCar(par) == b && GetCdr(par) == c &&
               GetIntValue(GetCar(par)) == 7L && GetIntValue(GetCdr(par)) == 9L);

    /* --- 6: TRAT indirecto ---
     * MyLISP guarda en la celda TRAT UN CellIdx que apunta a un TPAIR
     * con numerador y denominador (Math65 lo aplana; aqui no, ver
     * heap_ops.h). Esto prueba de paso que los accesores son
     * TAG-AGNOSTICOS: GetCar() sobre un TRAT devuelve su par interno. */
    rat = MakeRat(3L, 4L);
    inner = GetCar(rat);
    fputs_ascii("TRAT 3/4 (par interno): ", stdout);
    print_dec(GetIntValue(GetCar(inner)));
    fputs_ascii(" / ", stdout);
    print_dec(GetIntValue(GetCdr(inner)));
    ok_o_fallo(GetTag(rat) == TRAT && GetTag(inner) == TPAIR &&
               GetIntValue(GetCar(inner)) == 3L &&
               GetIntValue(GetCdr(inner)) == 4L);

    /* --- 7: TCLOSURE, tres CellIdx en 6 bytes ---
     * No tiene equivalente en Math65 (su TFUNCION solo guarda dos). Es
     * el caso que mas apura el payload de la celda. */
    p1 = MakeInt(1L);
    p2 = MakeInt(2L);
    p3 = MakeInt(3L);
    clo = MakeClosure(p1, p2, p3);
    fputs_ascii("TCLOSURE params/cuerpo/entorno: ", stdout);
    print_udec((unsigned long)GetClosureParams(clo)); putchar(' ');
    print_udec((unsigned long)GetClosureBody(clo)); putchar(' ');
    print_udec((unsigned long)GetClosureEnv(clo));
    ok_o_fallo(GetTag(clo) == TCLOSURE &&
               GetClosureParams(clo) == p1 &&
               GetClosureBody(clo) == p2 &&
               GetClosureEnv(clo) == p3);

    pausa();

    /* --- 8: TSYM, interning por NOMBRE --- */
    fputs_ascii("InternSym X dos veces: ", stdout);
    ok_o_fallo(test_ops_intern_x(&i1, &i2));

    fputs_ascii("InternSym CAR vs CDR distintos: ", stdout);
    ok_o_fallo(test_ops_intern_distintos(&i_car, &i_cdr));

    sim = MakeSym(i1);
    fputs_ascii("MakeSym -> GetSymIdx: ", stdout);
    print_udec((unsigned long)GetSymIdx(sim));
    ok_o_fallo(GetTag(sim) == TSYM && GetSymIdx(sim) == i1);

    fputs_ascii("nombre recuperado de symtab: ", stdout);
    if (test_ops_nombre_es_x(GetSymIdx(sim), texto, MAXSTRLEN + 1)) {
        fputs_ascii(texto, stdout);
        ok_o_fallo(1);
    } else {
        fputs_ascii(texto, stdout);
        ok_o_fallo(0);
    }

    /* --- 9: SYMLEN = 8 significativos (comportamiento documentado) --- */
    fputs_ascii("SYMLEN: dos nombres de 14 con 8 iguales colisionan: ", stdout);
    ok_o_fallo(test_ops_symlen_trunca(&i1, &i2));

    /* --- 10: TSTRING --- */
    fputs_ascii("TSTRING hola: ", stdout);
    if (test_ops_string_hola(&cadena, texto, MAXSTRLEN + 1)) {
        fputs_ascii(texto, stdout);
        ok_o_fallo(GetTag(cadena) == TSTRING);
    } else {
        fputs_ascii(texto, stdout);
        ok_o_fallo(0);
    }

    /* --- 11: primitivas del GC que viven en heap_ops.c ---
     * MyLISP no tiene heap_delete(): una celda solo vuelve a estar libre
     * pasando por el barrido. Se prueba el mecanismo completo: limpiar
     * marcas, marcar a mano lo que se quiere conservar, barrer, y
     * comprobar que NewCell() reutiliza un indice barrido.
     * Ojo: HeapSweep() libera TODA celda sin marca, NIL incluida -- por
     * eso NIL se marca explicitamente, igual que hara gc.c al tratarla
     * como raiz (Etapa 5). */
    a = MakeInt(555L);
    HeapClearMarks(HeapNextFree());
    SetMark(NIL_CELL, 1);
    SetMark(a, 1);
    HeapSweep();

    fputs_ascii("tras barrer, celdas libres = ", stdout);
    print_udec((unsigned long)HeapFreeCount());
    ok_o_fallo(HeapFreeCount() > 0 && GetIntValue(a) == 555L &&
               GetTag(NIL_CELL) == TNIL);

    reutilizada = MakeInt(777L);
    fputs_ascii("NewCell reutiliza indice barrido: ", stdout);
    print_udec((unsigned long)reutilizada);
    ok_o_fallo(reutilizada < HeapNextFree() && GetIntValue(reutilizada) == 777L &&
               reutilizada != a && GetIntValue(a) == 555L);

    pausa();

    /* --- 12: rango COMPLETO de Attic RAM ---
     * La prueba de verdad de esta etapa. Llena el heap hasta MAXCELL
     * (32 000 celdas x 8 bytes = 256 000 bytes de Attic RAM) escribiendo
     * en cada una un valor distinto, y despues relee las de los dos
     * extremos y la ultima. Si el direccionamiento __huge fallara al
     * cruzar un limite de banco de 64K, aqui se veria: 256 KB son
     * cuatro bancos largos.
     * Tarda un rato -- son 32 000 llamadas. Que tarde es informacion:
     * da una idea del coste real de una asignacion de celda. */
    heap_ops_init();
    fputs_ascii("llenando 32000 celdas de Attic RAM...\n", stdout);
    for (i = 1; i < MAXCELL; i++) {
        (void)MakeInt(i);
        if (HeapError) break;
    }
    fputs_ascii("celdas entregadas = ", stdout);
    print_udec((unsigned long)HeapNextFree());
    ok_o_fallo(HeapNextFree() == MAXCELL && !HeapError);

    fputs_ascii("releer celda 1 / 16000 / 31999: ", stdout);
    print_dec(GetIntValue((CellIdx)1)); putchar(' ');
    print_dec(GetIntValue((CellIdx)16000)); putchar(' ');
    print_dec(GetIntValue((CellIdx)31999));
    ok_o_fallo(GetIntValue((CellIdx)1) == 1L &&
               GetIntValue((CellIdx)16000) == 16000L &&
               GetIntValue((CellIdx)31999) == 31999L);

    /* --- 13: agotamiento detectado, no corrupcion silenciosa --- */
    HeapError = 0;
    (void)MakeInt(1L);
    fputs_ascii("celda 32001 -> HeapError: ", stdout);
    ok_o_fallo(HeapError == 1 && ErrorFlag == 1);

    /* --- resumen --- */
    putchar('\n');
    if (todo_bien) {
        fputs_ascii("TODAS LAS PRUEBAS OK\n", stdout);
    } else {
        fputs_ascii("HAY FALLOS -- revisar arriba\n", stdout);
    }

    return 0;
}
