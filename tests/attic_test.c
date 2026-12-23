#include <stdio.h>
#include "heap_ops.h"
#include "attic.h"
#include "numprint.h"
#include "petscii_display.h"
#include "input.h"

/* =========================================================================
 * MyLISP65 - Sonda de la ARITMETICA DE DIRECCIONES de Attic RAM
 * =========================================================================
 * SEGUNDA VERSION. La primera comprobaba que sizeof(Cell)/StrSlot/SymSlot
 * coincidieran con lo que attic.h supone -- y coincidian. El fallo estaba
 * en otro sitio, y lo destapo un numero imposible en el diagnostico de
 * load.c (decisiones 7.13):
 *
 *     SYM_EQUAL=20   sizeof(SymSlot)=17
 *     producto por locales  = 340      <- correcto
 *     producto en una expresion = 21505 <- basura
 *
 * 340 = 0x0154. 21505 = 0x5401. Son LOS DOS BYTES BAJOS INTERCAMBIADOS.
 * cc6502 genera mal el resultado de 32 bits cuando los operandos son
 * llamadas a funcion dentro de una misma expresion.
 *
 * Y eso explica la corrupcion: al escribirse la ranura de texto 5, el
 * desplazamiento 5*61 = 305 = 0x0131 se convierte en 0x3101 = 12545, que
 * cae en symtab + 345, o sea la ranura 20 de simbolos, byte 5 -- justo
 * donde aparecia "EQUAL" seguido de basura de cadena.
 *
 * Esta sonda MIDE las direcciones que la maquina calcula de verdad, en
 * vez de deducirlas. Para cada indice imprime el desplazamiento real de
 * STRTAB_PTR[i] y SYMTAB_PTR[i] frente al esperado. Todo se calcula con
 * valores en locales y una operacion por sentencia, para que la sonda no
 * sufra el mismo fallo que esta midiendo.
 * ========================================================================= */

#pragma require __preserve_zp

#define N_INDICES 10

static int todo_bien = 1;

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN]\n", stdout);
    leer_linea(basura, 2);
}

int main(void) {
    unsigned int i, t_celda, t_str, t_sym;
    unsigned long base, real, esperado;

    mega65_set_lowercase_charset();
    heap_ops_init();

    heap_tamanos(&t_celda, &t_str, &t_sym);

    fputs_ascii("ARITMETICA DE ATTIC RAM\n", stdout);
    fputs_ascii("sizeof celda/str/sym = ", stdout);
    print_udec((unsigned long)t_celda); putchar('/');
    print_udec((unsigned long)t_str);   putchar('/');
    print_udec((unsigned long)t_sym);   putchar('\n');
    fputs_ascii("attic.h supone       = ", stdout);
    print_udec((unsigned long)TAM_CELDA_ATTIC);   putchar('/');
    print_udec((unsigned long)TAM_STRSLOT_ATTIC); putchar('/');
    print_udec((unsigned long)TAM_SYMSLOT_ATTIC); putchar('\n');
    pausa();

    /* --- desplazamiento REAL de cada ranura de TEXTOS --- */
    fputs_ascii("STRTAB  i: real / esperado\n", stdout);
    base = (unsigned long)ATTIC_STRTAB;
    for (i = 0; i < N_INDICES; i++) {
        real = strtab_dir(i);
        real = real - base;
        esperado = (unsigned long)i;
        esperado = esperado * (unsigned long)t_str;

        print_udec((unsigned long)i);
        fputs_ascii(": ", stdout);
        print_udec(real);
        putchar('/');
        print_udec(esperado);
        if (real != esperado) {
            fputs_ascii(" ***", stdout);
            todo_bien = 0;
        }
        putchar('\n');
    }
    pausa();

    /* --- desplazamiento REAL de cada ranura de SIMBOLOS --- */
    fputs_ascii("SYMTAB  i: real / esperado\n", stdout);
    base = (unsigned long)ATTIC_SYMTAB;
    for (i = 0; i < N_INDICES; i++) {
        real = symtab_dir(i);
        real = real - base;
        esperado = (unsigned long)i;
        esperado = esperado * (unsigned long)t_sym;

        print_udec((unsigned long)i);
        fputs_ascii(": ", stdout);
        print_udec(real);
        putchar('/');
        print_udec(esperado);
        if (real != esperado) {
            fputs_ascii(" ***", stdout);
            todo_bien = 0;
        }
        putchar('\n');
    }

    fputs_ascii("\n", stdout);
    fputs_ascii(todo_bien ? "DIRECCIONES CORRECTAS\n"
                          : "*** DIRECCIONES MAL CALCULADAS ***\n", stdout);
    pausa();
    return 0;
}
