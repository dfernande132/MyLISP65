#include <stdint.h>
#include <stdbool.h>
#include <calypsi/intrinsics6502.h>

/* =========================================================================
 * MyLISP65 - Sonda MINIMA de las rutinas de fichero del KERNAL (Etapa 6)
 * =========================================================================
 * mylisp65_kernal_probe.prg. Enlaza UN SOLO objeto propio: este fichero.
 * Ni fileio.o, ni numprint.o, ni petscii_display.o, ni input.o. Es
 * deliberado: la sonda anterior (file_test.c) descarrilo la maquina y
 * llenó la pantalla de basura, y con cinco objetos en el enlace no hay
 * forma de saber si el fallo esta en el mecanismo del KERNAL o en el
 * codigo que lo rodea. Aqui no hay codigo alrededor.
 *
 * TAMPOCO USA fileio.c: reproduce sus llamadas a mano, en el mismo orden,
 * para separar "el mecanismo KERNAL no funciona como creemos" de "fileio.c
 * tiene un fallo de logica". Si esta sonda pasa entera, el fallo esta en
 * fileio.c o en el arnes; si muere, esta en el mecanismo y sabemos en que
 * llamada exacta.
 *
 * COMO LEE EL RESULTADO
 * -----------------------------------------------------------------------
 * Imprime un rotulo, ESPERA A QUE PULSES UNA TECLA, y solo entonces hace
 * el paso siguiente. La pausa es lo importante: si el paso mata la
 * maquina, la basura que salga despues ya no borra lo que leiste, porque
 * tu ya lo has visto. El ULTIMO ROTULO QUE APARECIO es el paso que estaba
 * a punto de ejecutarse cuando murio.
 *
 * No hay pausa entre CHKIN y CLRCHN a proposito: con el canal de entrada
 * apuntando al fichero, GETIN ($FFE4) leeria del FICHERO en vez del
 * teclado y la pausa no volveria nunca. Esos dos pasos van juntos.
 *
 * Todo se imprime con CHROUT ($FFD2) directo, sin stdio y sin
 * fputs_ascii(): el texto es todo mayusculas ASCII, que en PETSCII son
 * los mismos bytes, asi que se ve bien con cualquier banco de fuente y no
 * hace falta tocar el juego de caracteres.
 * ========================================================================= */

#define CHROUT(c)  ((void (*)(char))0xffd2)(c)
#define GETIN()    ((unsigned char (*)(void))0xffe4)()

extern void    __set_filename(const char *, uint8_t len);
extern uint8_t __set_logical_file(uint8_t fd, uint8_t device,
                                  uint8_t secondary);
extern bool    __chkin(uint8_t fd);

typedef bool          (*kernal_abrir_t)(void);
typedef void          (*kernal_cerrar_t)(uint8_t);
typedef void          (*kernal_nada_t)(void);
typedef unsigned char (*kernal_byte_t)(void);

#define KERNAL_OPEN    ((kernal_abrir_t)  0xffc0)
#define KERNAL_CLOSE   ((kernal_cerrar_t) 0xffc3)
#define KERNAL_CLRCHN  ((kernal_nada_t)   0xffcc)
#define KERNAL_CHRIN   ((kernal_byte_t)   0xffcf)
#define KERNAL_READST  ((kernal_byte_t)   0xffb7)

/* Parametrizables desde el Makefile con -D, para no tener que editar este
 * fichero cada vez que hay que probar otra combinacion: el recurso escaso
 * es la ronda de compilar-y-probar de Dani, no el codigo. */
#ifndef DISPOSITIVO
#define DISPOSITIVO 8
#endif
#ifndef NOMBRE_FICHERO
#define NOMBRE_FICHERO "PRUEBA.TXT"
#endif

#define FICHERO_LOGICO 2
#define SECUNDARIA 2

static const char NOMBRE[] = NOMBRE_FICHERO;
#define NOMBRE_LARGO (sizeof(NOMBRE) - 1)

static void texto(const char *s) {
    while (*s) {
        CHROUT(*s);
        s++;
    }
}

static void nueva_linea(void) {
    CHROUT('\r');   /* el KERNAL avanza de renglon con retorno de carro */
}

/* Decimal sin numprint.o: tres digitos, con ceros a la izquierda. Menos
 * bonito y muchisimo menos codigo alrededor de lo que se esta midiendo. */
static void numero(unsigned char v) {
    CHROUT((char)('0' + (v / 100)));
    CHROUT((char)('0' + ((v / 10) % 10)));
    CHROUT((char)('0' + (v % 10)));
}

static void rotulo_y_pausa(const char *s) {
    texto(s);
    texto("  <TECLA>");
    nueva_linea();
    while (GETIN() == 0) {
        /* espera activa */
    }
}

int main(void) {
    unsigned char st;
    unsigned char byte_leido;
    bool fallo;

    nueva_linea();
    texto("SONDA KERNAL  DEV=");
    numero(DISPOSITIVO);
    texto("  ");
    texto(NOMBRE);
    nueva_linea();
    nueva_linea();

    rotulo_y_pausa("1 SETLFS");
    __set_logical_file(FICHERO_LOGICO, DISPOSITIVO, SECUNDARIA);

    rotulo_y_pausa("2 SETNAM");
    __set_filename(NOMBRE, (uint8_t)NOMBRE_LARGO);

    rotulo_y_pausa("3 OPEN");
    fallo = __kernel_call_failed(KERNAL_OPEN());

    texto(">> OPEN FALLO=");
    numero(fallo ? 1 : 0);
    texto("   (0=ABRIO)");
    nueva_linea();

    rotulo_y_pausa("4 READST");
    st = KERNAL_READST();
    texto(">> ST TRAS OPEN=");
    numero(st);
    nueva_linea();
    texto("   000=BIEN 128=SIN UNIDAD");
    nueva_linea();
    texto("   002=ERROR 066=NO EXISTE");
    nueva_linea();

    /* CHKIN + CHRIN + CLRCHN van SIN pausa entre medias: con el canal de
     * entrada en el fichero, GETIN leeria del fichero. */
    rotulo_y_pausa("5 CHKIN+CHRIN+CLRCHN");
    fallo = __kernel_call_failed(__chkin(FICHERO_LOGICO));
    byte_leido = KERNAL_CHRIN();
    st = KERNAL_READST();
    KERNAL_CLRCHN();

    texto("   CHKIN FALLO=");
    numero(fallo ? 1 : 0);
    texto("  BYTE=");
    numero(byte_leido);
    texto("  ST=");
    numero(st);
    nueva_linea();
    texto("   ESPERADO BYTE=065 ST=000");
    nueva_linea();

    rotulo_y_pausa("6 CLOSE");
    KERNAL_CLOSE(FICHERO_LOGICO);

    texto("FIN - LOS 6 PASOS PASARON");
    nueva_linea();

    while (GETIN() == 0) {
        /* que no se vuelva a BASIC y borre la pantalla */
    }
    return 0;
}
