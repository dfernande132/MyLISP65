/* COPIA del interprete: no editar aqui (tools/traer_lisp.py). */
#include "parser.h"

int ContarParentesis(const char *s) {
    /* Locales `static`: esta funcion no es reentrante (no se llama a si
     * misma ni forma parte de ningun ciclo), asi que es SEGURO. En 6502
     * evita el direccionamiento relativo a la pila de C; no esta medido
     * si compensa frente a locales automaticas. */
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
