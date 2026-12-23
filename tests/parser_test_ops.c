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

#include "parser_test_ops.h"
#include "lexer.h"
#include "parser.h"

/* Compilado SIN --string-literals=shifted-petscii -- ver la cabecera. */

static int comparar(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static void copiar(const char *origen, char *destino, unsigned int max) {
    unsigned int i = 0;
    while (origen[i] != '\0' && (i + 1) < max) {
        destino[i] = origen[i];
        i++;
    }
    destino[i] = '\0';
}

int test_lex_enteros(long *v1, long *v2) {
    SetLine("42 -7");
    NextToken();
    if (LastType != TOK_INT) return 0;
    *v1 = LastInt;
    NextToken();
    if (LastType != TOK_INT) return 0;
    *v2 = LastInt;
    NextToken();
    return (*v1 == 42L && *v2 == -7L && LastType == TOK_EOF);
}

int test_lex_racional(long *num, long *den) {
    SetLine("3/4");
    NextToken();
    if (LastType != TOK_RAT) return 0;
    *num = LastRatNum;
    *den = LastRatDen;
    return (*num == 3L && *den == 4L);
}

int test_lex_flotante(float *v) {
    SetLine("2.5");
    NextToken();
    if (LastType != TOK_FLOAT) return 0;
    *v = LastFloat;
    return (*v == 2.5f);
}

/* El lexer pasa los simbolos a MAYUSCULAS (lexer.c) -- por eso
 * (defun f (x) ...) y (DEFUN F (X) ...) son el mismo programa. Es
 * comportamiento del lenguaje, no del port. */
int test_lex_simbolo(char *destino, unsigned int max) {
    SetLine("hola");
    NextToken();
    copiar(LastText, destino, max);
    return (LastType == TOK_SYMBOL && comparar(LastText, "HOLA"));
}

/* Los caracteres - ? ! < valen dentro de un simbolo (pero no como
 * primer caracter) -- REFERENCIA_TECNICA_NEXT seccion 5. */
int test_lex_simbolo_raro(char *destino, unsigned int max) {
    SetLine("par? mi-fun");
    NextToken();
    copiar(LastText, destino, max);
    if (!(LastType == TOK_SYMBOL && comparar(LastText, "PAR?"))) return 0;
    NextToken();
    return (LastType == TOK_SYMBOL && comparar(LastText, "MI-FUN"));
}

/* Los strings NO se pasan a mayusculas -- es la diferencia visible
 * entre un simbolo y un string en el lexer. */
int test_lex_string(char *destino, unsigned int max) {
    SetLine("\"Hola Mundo\"");
    NextToken();
    copiar(LastText, destino, max);
    return (LastType == TOK_STRING && comparar(LastText, "Hola Mundo"));
}

int test_lex_operadores(void) {
    SetLine("+ * = / < > <= >=");
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "+"))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "*"))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "="))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "/"))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "<"))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, ">"))  return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, "<=")) return 0;
    NextToken(); if (LastType != TOK_SYMBOL || !comparar(LastText, ">=")) return 0;
    NextToken();
    return (LastType == TOK_EOF);
}

int test_lex_delimitadores(void) {
    SetLine("( ) '");
    NextToken(); if (LastType != TOK_LPAREN) return 0;
    NextToken(); if (LastType != TOK_RPAREN) return 0;
    NextToken(); if (LastType != TOK_QUOTE)  return 0;
    NextToken();
    return (LastType == TOK_EOF);
}

int test_lex_comentario(void) {
    SetLine("1 ; esto no cuenta (ni estos parentesis)");
    NextToken();
    if (LastType != TOK_INT || LastInt != 1L) return 0;
    NextToken();
    return (LastType == TOK_EOF);
}

int test_lex_desbordamiento(void) {
    SetLine("99999999999");
    NextToken();
    return (LastType == TOK_ERROR);
}

/* --- bloque 2 --- */

static const char *ENTRADAS[NUM_CASOS_PARSER] = {
    "42",
    "-7",
    "3/4",
    "2.5",
    "hola",
    "\"Hola Mundo\"",
    "()",
    "(1 2 3)",
    "(+ 1 (* 2 3))",
    "'(1 2 3)",
    "(defun f (x) (* x x))",
    "(cond ((null l) 0) (t 1))"
};

const char *test_entrada_parser(int i) {
    if (i < 0 || i >= NUM_CASOS_PARSER) return "";
    return ENTRADAS[i];
}

/* --- bloque 3 --- */

static char buffer_prof[260];

const char *test_construir_anidado(int n) {
    int i, j = 0;
    if (n < 1 || n > 120) return 0;
    for (i = 0; i < n; i++) buffer_prof[j++] = '(';
    buffer_prof[j++] = '1';
    for (i = 0; i < n; i++) buffer_prof[j++] = ')';
    buffer_prof[j] = '\0';
    return buffer_prof;
}

const char *test_construir_lista(int n) {
    int i, j = 0;
    if (n < 1 || n > 120) return 0;
    buffer_prof[j++] = '(';
    for (i = 0; i < n; i++) {
        buffer_prof[j++] = '1';
        buffer_prof[j++] = ' ';
    }
    buffer_prof[j++] = ')';
    buffer_prof[j] = '\0';
    return buffer_prof;
}

/* --- diagnostico de la Etapa 2 ---
 * Devuelven, tal cual estan compilados EN ESTE FICHERO (que va SIN el
 * flag PETSCII), los literales contra los que comparan test_lex_simbolo
 * y test_lex_string. parser_test.c vuelca sus bytes junto a los del
 * texto que ha producido el lexer: si los dos volcados coinciden y aun
 * asi la comparacion falla, el problema es la comparacion; si difieren,
 * dice exactamente cual de los dos lados esta traducido. Se anaden
 * porque los dos casos fallaron en Xemu sin que la causa se pudiera
 * deducir leyendo el codigo (decisiones 3.5). */
const char *test_esperado_simbolo(void) { return "HOLA"; }
const char *test_esperado_string(void)  { return "Hola Mundo"; }


/* --- salidas esperadas del bloque 2 ---
 * VIVEN AQUI, no en parser_test.c. La primera version las tenia alli
 * "porque son texto para mostrar", y eso creo literales IDENTICOS en
 * los dos ficheros ("HOLA", "\"Hola Mundo\"") -- que el enlazador
 * fusiona, quedandose con la copia del fichero compilado CON el flag.
 * Ese fue el bug de la Etapa 2 (decisiones 3.8). Teniendolas aqui, en
 * el fichero SIN flag, son ASCII real y se imprimen con fputs_ascii(),
 * igual que cualquier otro dato de tiempo de ejecucion. */
static const char *ESPERADAS[NUM_CASOS_PARSER] = {
    "42",
    "-7",
    "3/4",
    "2.5000",
    "HOLA",
    "\"Hola Mundo\"",
    "NIL",
    "(1 2 3)",
    "(+ 1 (* 2 3))",
    "(QUOTE (1 2 3))",
    "(DEFUN F (X) (* X X))",
    "(COND ((NULL L) 0) (T 1))"
};

const char *test_esperado_parser(int i) {
    if (i < 0 || i >= NUM_CASOS_PARSER) return "";
    return ESPERADAS[i];
}
