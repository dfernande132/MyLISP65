#include <stdio.h>
#include "fileio.h"
#include "numprint.h"
#include "petscii_display.h"
#include "input.h"

/* =========================================================================
 * MyLISP65 - Arnes de fileio.c (Etapa 6)
 * =========================================================================
 * Binario independiente (mylisp65_file_test.prg). No toca mylisp65.prg.
 *
 * SEGUNDA VERSION. La primera probaba cuatro combinaciones de dispositivo
 * y nombre porque no sabiamos ninguna de las dos cosas, y descarrilo la
 * maquina: pantalla entera de basura, sin un solo dato aprovechable. La
 * sonda minima kernal_probe.c (un objeto, sin fileio.o, con pausa entre
 * paso y paso) resolvio tres de las cuatro incognitas SIN descarrilar:
 *
 *   - dispositivo 8, D81 en Drive-8 de Xemu (menu Disks / Cart)
 *   - nombre PELADO: "PRUEBA.TXT" sin ",S,R". OPEN FALLO=000, ST=000.
 *     La direccion secundaria 2 basta con el DOS del MEGA65.
 *   - CHRIN NO traduce: primer byte 065 = 'A' en ASCII crudo. Si hubiera
 *     intercambio de caja habria salido 097.
 *
 * Lo unico que la sonda minima NO llego a medir es el comportamiento del
 * ULTIMO byte, porque solo leyo uno. Eso es lo que mide la Fase 2 de aqui.
 *
 * EL DISPOSITIVO 12 SE RETIRA de la tabla. Era la unica diferencia real
 * entre este arnes y la sonda que si funciono, y por tanto el sospechoso
 * del descarrile. La comprobacion de esa sospecha NO se hace aqui: se
 * hace en mylisp65_kernal_probe12.prg, aislada, donde un cuelgue no se
 * lleva por delante ninguna otra medida. Mezclar las dos cosas es
 * exactamente el error que costo la primera pantalla de basura.
 * ========================================================================= */

#pragma require __preserve_zp

#define MAX_BYTES_VOLCADOS 40
#define MAX_LINEAS 6
#define TAM_LINEA 80

static const char *NOMBRES[2] = {
    "PRUEBA.TXT",       /* el que la sonda minima confirmo que abre */
    "PRUEBA.TXT,S,R"    /* convenio Commodore; se prueba por completitud */
};

static void pausa(void) {
    char basura[4];
    fputs_ascii("\n[RETURN para seguir]\n", stdout);
    leer_linea(basura, 2);
}

/* Volcado con el ESTADO al lado de cada byte. Es el formato que contesta
 * la cuarta incognita de un vistazo: si el ultimo byte sale como
 * "41(64)", el KERNAL marca EOF AL devolver el ultimo byte y ese byte
 * vale -- que es lo que asume leer_byte_bruto(). Si sale "41(0)" y hay
 * una lectura mas detras, el convenio es el otro. */
static void volcar_bytes(void) {
    unsigned char b;
    int n = 0;
    int en_linea = 0;

    while (n < MAX_BYTES_VOLCADOS && fichero_leer_byte(&b)) {
        print_udec((unsigned long)b);
        putchar('(');
        print_udec((unsigned long)fichero_ultimo_estado());
        putchar(')');
        putchar(' ');
        n++;
        en_linea++;
        if (en_linea == 5) {
            putchar('\n');
            en_linea = 0;
        }
    }
    if (en_linea != 0) {
        putchar('\n');
    }

    fputs_ascii("leidos ", stdout);
    print_udec((unsigned long)n);
    fputs_ascii(" de 14 esperados\n", stdout);
}

int main(void) {
    int i;
    int bueno = -1;
    char linea[TAM_LINEA];
    int nl;

    mega65_set_lowercase_charset();

    fputs_ascii("MyLISP65 - arnes de fileio (Etapa 6)\n", stdout);
    fputs_ascii("PRUEBA.TXT, dev 8, 14 bytes\n\n", stdout);

    /* --- FASE 1: que forma del nombre abre --- */
    for (i = 0; i < 2; i++) {
        fputs_ascii(NOMBRES[i], stdout);
        fputs_ascii(" -> ", stdout);
        if (fichero_abrir(NOMBRES[i], FICHERO_DISPOSITIVO_D81)) {
            fputs_ascii("ABRE\n", stdout);
            if (bueno < 0) {
                bueno = i;
            }
            fichero_cerrar();
        } else {
            fputs_ascii("no (st ", stdout);
            print_udec((unsigned long)fichero_ultimo_estado());
            fputs_ascii(")\n", stdout);
        }
    }

    if (bueno < 0) {
        fputs_ascii("\nninguna forma abre. disco puesto?\n", stdout);
        pausa();
        return 0;
    }

    /* --- FASE 2: bytes crudos, con el estado de cada uno --- */
    pausa();
    fputs_ascii("FASE 2 - bytes  formato byte(st)\n", stdout);
    if (fichero_abrir(NOMBRES[bueno], FICHERO_DISPOSITIVO_D81)) {
        volcar_bytes();
        fichero_cerrar();
    } else {
        fputs_ascii("no reabre\n", stdout);
    }
    fputs_ascii("esperado 65 90 97 122 48 57 10\n", stdout);
    fputs_ascii("         40 43 32 49 32 50 41\n", stdout);

    /* --- FASE 3: el troceado en lineas, que es lo que LOAD usara --- */
    pausa();
    fputs_ascii("FASE 3 - lineas, entre corchetes\n", stdout);
    if (fichero_abrir(NOMBRES[bueno], FICHERO_DISPOSITIVO_D81)) {
        nl = 0;
        while (nl < MAX_LINEAS && fichero_leer_linea(linea, TAM_LINEA)) {
            nl++;
            print_udec((unsigned long)nl);
            putchar('[');
            fputs_ascii(linea, stdout);
            putchar(']');
            putchar('\n');
        }
        fichero_cerrar();
        fputs_ascii("lineas ", stdout);
        print_udec((unsigned long)nl);
        fputs_ascii(" de 2 esperadas\n", stdout);
    } else {
        fputs_ascii("no reabre\n", stdout);
    }
    fputs_ascii("esperado 1[AZaz09] 2[(+ 1 2)]\n", stdout);

    pausa();
    return 0;
}
