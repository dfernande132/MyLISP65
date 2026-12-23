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
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "parser_test_ops.h"
#include "numprint.h"
#include "petscii_display.h"
#include "input.h"
#include "colors.h"

/* =========================================================================
 * MyLISP65 - Arnes del lexer, el parser y el printer (Etapa 2)
 * =========================================================================
 * Binario independiente (mylisp65_parser_test.prg). Compilado CON
 * --string-literals=shifted-petscii: solo imprime. Las expresiones de
 * prueba, que son DATO para el lexer, viven en parser_test_ops.c.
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

/* Vuelca los bytes de una cadena en decimal. Es la herramienta que
 * distingue "el lexer produjo algo distinto" de "el literal contra el
 * que comparo esta traducido": los dos se ven igual en pantalla y solo
 * los bytes lo dicen. */
static void volcar_bytes(const char *s) {
    while (*s != '\0') {
        print_udec((unsigned long)(unsigned char)*s);
        putchar(' ');
        s++;
    }
}

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN para seguir]\n", stdout);
    leer_linea(basura, 2);
}

/* Las salidas esperadas ya NO viven aqui: se mudaron a
 * parser_test_ops.c. Tenerlas en este fichero creaba literales
 * identicos en los dos ("HOLA", etc.), el enlazador los fusionaba, y
 * la copia que sobrevivia era la de ESTE fichero -- que va CON el flag.
 * Ese era el bug de la Etapa 2. Ver decisiones 3.8. */

/* Parsea una linea completa y devuelve la celda raiz. Replica lo que
 * hara el REPL en la Etapa 4: parser_init() por expresion (resetea el
 * contador de profundidad), NextToken() una vez antes de ParseExpr(). */
static CellIdx parsear(const char *texto) {
    parser_init();
    ErrorFlag = 0;
    SetLine(texto);
    NextToken();
    if (LastType == TOK_EOF) return NIL_CELL;
    return ParseExpr();
}

int main(void) {
    long v1, v2, num, den;
    float f;
    char texto[MAXSTRLEN + 1];
    CellIdx raiz;
    int i;

    /* Sin esto, todo lo que salga por fputs_ascii(, stdout) aparece con las
     * mayusculas y minusculas cambiadas: el arnes arrancaba con el banco
     * de fuente de mayusculas+graficos. Faltaba en la primera version y
     * fue lo que hizo dudar de si fallaba el lexer (decisiones 3.5). */
    mega65_set_lowercase_charset();

    fputs_ascii("MyLISP65 - lexer / parser / printer (Etapa 2)\n\n", stdout);

    heap_ops_init();
    parser_init();

    /* ================= bloque 1: el lexer ================= */
    fputs_ascii("-- lexer --\n", stdout);

    fputs_ascii("enteros 42 -7: ", stdout);
    if (test_lex_enteros(&v1, &v2)) {
        print_dec(v1); putchar(' '); print_dec(v2);
        ok_o_fallo(1);
    } else {
        print_dec(v1); putchar(' '); print_dec(v2);
        ok_o_fallo(0);
    }

    fputs_ascii("racional 3/4: ", stdout);
    if (test_lex_racional(&num, &den)) {
        print_dec(num); putchar('/'); print_dec(den);
        ok_o_fallo(1);
    } else {
        ok_o_fallo(0);
    }

    fputs_ascii("flotante 2.5: ", stdout);
    if (test_lex_flotante(&f)) {
        print_float_dec(f, 4);
        ok_o_fallo(1);
    } else {
        ok_o_fallo(0);
    }

    fputs_ascii("simbolo hola -> ", stdout);
    i = test_lex_simbolo(texto, MAXSTRLEN + 1);
    fputs_ascii(texto, stdout);
    ok_o_fallo(i);
    if (!i) {
        fputs_ascii("   lexer dio : ", stdout); volcar_bytes(texto); putchar('\n');
        fputs_ascii("   esperado  : ", stdout); volcar_bytes(test_esperado_simbolo()); putchar('\n');
    }

    fputs_ascii("simbolo par? / mi-fun: ", stdout);
    i = test_lex_simbolo_raro(texto, MAXSTRLEN + 1);
    fputs_ascii(texto, stdout);
    ok_o_fallo(i);

    fputs_ascii("string sin pasar a mayusculas: ", stdout);
    i = test_lex_string(texto, MAXSTRLEN + 1);
    fputs_ascii(texto, stdout);
    ok_o_fallo(i);
    if (!i) {
        fputs_ascii("   lexer dio : ", stdout); volcar_bytes(texto); putchar('\n');
        fputs_ascii("   esperado  : ", stdout); volcar_bytes(test_esperado_string()); putchar('\n');
    }

    fputs_ascii("operadores + * = / < > <= >=", stdout);
    ok_o_fallo(test_lex_operadores());

    fputs_ascii("delimitadores ( ) '", stdout);
    ok_o_fallo(test_lex_delimitadores());

    fputs_ascii("comentario con ;", stdout);
    ok_o_fallo(test_lex_comentario());

    fputs_ascii("desbordamiento de entero", stdout);
    ok_o_fallo(test_lex_desbordamiento());

    pausa();

    /* ============ bloque 2: parser + printer, ida y vuelta ============ */
    fputs_ascii("-- parser + printer (comparar las dos columnas) --\n", stdout);

    for (i = 0; i < NUM_CASOS_PARSER; i++) {
        fputs_ascii(test_entrada_parser(i), stdout);
        fputs_ascii(" => ", stdout);
        raiz = parsear(test_entrada_parser(i));
        PrintExpr(raiz);
        fputs_ascii("   [", stdout);
        /* fputs_ascii, no fputs: ahora la esperada viene de
         * parser_test_ops.c, que es ASCII real de tiempo de ejecucion. */
        fputs_ascii(test_esperado_parser(i), stdout);
        fputs_ascii("]\n", stdout);
        if (ErrorFlag) {
            fputs_ascii("   ^ ErrorFlag activo\n", stdout);
            todo_bien = 0;
        }
        /* parser.c deja la tinta en COLOR_ERROR a proposito (lo mismo
         * hacia en el Next), y ahi quien la restauraba era el prompt del
         * REPL. Aqui no hay prompt, asi que la restaura el arnes -- si
         * no, a partir del primer error todo sale en rojo. */
        INK(COLOR_ENTRADA);
    }

    pausa();

    /* ============ bloque 3: la profundidad que hace falta ============
     * Los picos MEDIDOS simulando este mismo contador sobre los nueve
     * programas .lsp del proyecto son: CAS.lsp 31, TicTacToe.lsp 33, y
     * el resto por debajo. Estos tres casos reproducen ese orden de
     * magnitud con el tope por defecto (40) puesto. Si alguno da error,
     * el tope se queda corto para la carga real y CAS.LSP no cargaria. */
    fputs_ascii("-- profundidad: la que pide la carga real --\n", stdout);

    fputs_ascii("anidado 15 (= 30 de contador): ", stdout);
    raiz = parsear(test_construir_anidado(15));
    print_udec((unsigned long)ParserProfundidadMaxima);
    ok_o_fallo(!ErrorFlag);
    INK(COLOR_ENTRADA);

    fputs_ascii("lista plana de 30 elementos: ", stdout);
    raiz = parsear(test_construir_lista(30));
    print_udec((unsigned long)ParserProfundidadMaxima);
    ok_o_fallo(!ErrorFlag);
    INK(COLOR_ENTRADA);

    fputs_ascii("y con el tope justo, error limpio: ", stdout);
    ParserTope = 12;
    raiz = parsear(test_construir_anidado(20));
    ParserTope = PROFUNDIDAD_MAXIMA;
    ok_o_fallo(ErrorFlag == 1);
    INK(COLOR_ENTRADA);

    fputs_ascii("el interprete sigue vivo: ", stdout);
    raiz = parsear(test_entrada_parser(8));   /* (+ 1 (* 2 3)) */
    PrintExpr(raiz);
    ok_o_fallo(!ErrorFlag);
    INK(COLOR_ENTRADA);

    fputs_ascii("profundidad de impresion alcanzada: ", stdout);
    print_udec((unsigned long)PrinterProfundidadMaxima);
    putchar('\n');

    pausa();

    /* El bloque 4 (sonda del techo de la pila hardware) se ha RETIRADO:
     * ya cumplio su funcion. Midio anidado 40 (contador 80) sobrevive /
     * anidado 42 (contador 84) cuelga, y de ahi salio
     * PROFUNDIDAD_MAXIMA = 55 (decisiones 3.10). Mantenerlo obligaria a
     * reiniciar Xemu en cada pasada para no aportar nada nuevo. Vuelve
     * a hacer falta cuando el evaluador de la Etapa 3 anada sus propios
     * marcos por debajo: entonces se remide, no se supone. */

    /* --- resumen --- */
    putchar('\n');
    if (todo_bien) {
        fputs_ascii("TODAS LAS PRUEBAS OK\n", stdout);
    } else {
        fputs_ascii("HAY FALLOS -- revisar arriba\n", stdout);
    }

    return 0;
}
