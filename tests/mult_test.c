#include <stdio.h>
#include "attic.h"
#include "heap_ops.h"
#include "numprint.h"
#include "petscii_display.h"
#include "input.h"

/* =========================================================================
 * MyLISP65 - Que tamanos de ranura calcula bien cc6502 (Etapa 7)
 * =========================================================================
 * MEDIDO ya (decisiones 7.13): la indexacion de un puntero __huge con
 * ranura de 61 bytes devuelve la direccion con LOS DOS BYTES BAJOS
 * INTERCAMBIADOS, y con ranura de 17 la devuelve bien.
 *
 *     strtab (61)  i=5 -> 12545 en vez de 305   (0x0131 -> 0x3101)
 *     symtab (17)  todos correctos
 *
 * La explicacion que encaja: 17 = 16+1, y el compilador lo expande en
 * linea con un desplazamiento y una suma. 61 no lo expande: llama a la
 * rutina general de multiplicacion de 32 bits, y ESA es la que devuelve
 * el resultado con los bytes cambiados. Encaja tambien con que 20*17
 * fallara cuando los dos operandos eran variables (sin constante que
 * expandir, tambien va por la rutina).
 *
 * Pero eso es una EXPLICACION, no una medida. Lo que decide el arreglo es
 * saber QUE tamanos son seguros, y eso se pregunta a la maquina.
 *
 * Se prueban los tamanos relevantes: los que ya usa el proyecto (1, 2, 4,
 * 7, 8, 17, 61), el que habia antes de romperse (37) y los candidatos a
 * sustituir al 61 (32, 64). Para cada uno se compara la direccion que
 * calcula la INDEXACION de un puntero __huge contra la calculada con
 * variables locales y una operacion por sentencia, que ya sabemos que es
 * la forma correcta.
 * ========================================================================= */

#pragma require __preserve_zp

typedef struct { unsigned char b[1];  } R1;
typedef struct { unsigned char b[2];  } R2;
typedef struct { unsigned char b[4];  } R4;
typedef struct { unsigned char b[7];  } R7;
typedef struct { unsigned char b[8];  } R8;
typedef struct { unsigned char b[16]; } R16;
typedef struct { unsigned char b[17]; } R17;
typedef struct { unsigned char b[32]; } R32;
typedef struct { unsigned char b[37]; } R37;
typedef struct { unsigned char b[61]; } R61;
typedef struct { unsigned char b[64]; } R64;

#define BASE ATTIC_LIBRE

static int todo_bien = 1;

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN]\n", stdout);
    leer_linea(basura, 2);
}

/* Un solo sitio decide si un tamano es seguro: compara la direccion que
 * sale de indexar contra la calculada a mano. 'real' llega ya calculada
 * por quien llama, porque el tipo del puntero tiene que ser concreto. */
static void juzgar(unsigned int tam, unsigned int i,
                   unsigned long real, int *ok_tam) {
    unsigned long esperado;
    unsigned long off;

    esperado = (unsigned long)i;
    esperado = esperado * (unsigned long)tam;
    off = real - (unsigned long)BASE;

    if (off != esperado) {
        *ok_tam = 0;
        todo_bien = 0;
    }
}

#define PROBAR(TIPO, TAM)                                                  \
    do {                                                                   \
        unsigned int i;                                                    \
        int ok = 1;                                                        \
        unsigned long dir;                                                 \
        for (i = 0; i < 10; i++) {                                         \
            dir = (unsigned long)(void __huge *)&((TIPO __huge *)BASE)[i]; \
            juzgar((TAM), i, dir, &ok);                                    \
        }                                                                  \
        fputs_ascii("ranura ", stdout);                                    \
        print_udec((unsigned long)(TAM));                                  \
        fputs_ascii(ok ? " OK\n" : " *** MAL ***\n", stdout);              \
    } while (0)

int main(void) {
    mega65_set_lowercase_charset();

    fputs_ascii("TAMANOS DE RANURA SEGUROS\n\n", stdout);

    PROBAR(R1,   1);
    PROBAR(R2,   2);
    PROBAR(R4,   4);
    PROBAR(R7,   7);
    PROBAR(R8,   8);
    PROBAR(R16, 16);
    PROBAR(R17, 17);
    pausa();
    PROBAR(R32, 32);
    PROBAR(R37, 37);
    PROBAR(R61, 61);
    PROBAR(R64, 64);

    fputs_ascii("\n", stdout);
    fputs_ascii(todo_bien ? "TODOS CORRECTOS\n" : "HAY TAMANOS ROTOS\n", stdout);
    fputs_ascii("\nlas zonas actuales usan\n1,2,4,7,8,17 y 61\n", stdout);
    pausa();
    return 0;
}
