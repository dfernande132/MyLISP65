/* disco_cbm.c - la parte de disco de plat.h con el KERNAL: C64, C128 y MEGA65. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <calypsi/intrinsics6502.h>
#include "../plat.h"
#include "disco_cbm.h"

#define BYTE(d) (*(volatile unsigned char *) (d))
#define CHROUT ((void (*)(unsigned char)) 0xffd2)

/* Envolturas del KERNAL de la biblioteca de Calypsi, como en el interprete. */
extern void __set_filename(const char *, uint8_t len);
extern uint8_t __set_logical_file(uint8_t fd, uint8_t device, uint8_t secondary);
extern bool __chkin(uint8_t fd);
extern bool __chkout(uint8_t fd);
#define OPEN ((bool (*)(void)) 0xffc0)
#define CLOSE ((void (*)(uint8_t)) 0xffc3)
#define CLRCHN ((void (*)(void)) 0xffcc)
#define CHRIN ((unsigned char (*)(void)) 0xffcf)
#define READST ((unsigned char (*)(void)) 0xffb7)

#define UNIDAD 8
#define F_DATOS 2
#define F_ESTADO 15
#define ST_FIN 0x40

static unsigned char fin;               /* no queda nada por leer */
static unsigned char estado_abierto;

#define LISTEN ((void (*)(unsigned char)) 0xffb1)
#define SECOND ((void (*)(unsigned char)) 0xff93)
#define UNLSN ((void (*)(void)) 0xffae)

/* Si la unidad no esta, CHKIN no vuelve nunca (el KERNAL espera en $EDD6 a que
 * alguien tome el bus): se pregunta antes con LISTEN, que si vuelve. */
static unsigned char hay_unidad(void) {
    BYTE(0x90) = 0;                         /* ST */
    LISTEN(UNIDAD);
    SECOND(0x60 | F_ESTADO);
    UNLSN();
    return (BYTE(0x90) & 0x80) == 0;
}

static unsigned char abre(unsigned char logico, unsigned char sec, const char *nombre) {
    __set_logical_file(logico, UNIDAD, sec);
    __set_filename(nombre, (uint8_t) strlen(nombre));
    if (__kernel_call_failed(OPEN()) || (READST() & 0x80)) {
        CLOSE(logico);
        return 0;
    }
    return 1;
}

/* El canal 15 se abre una vez: cerrarlo cierra los demas ficheros. */
static unsigned char abre_estado(void) {
    char nada[PL_MSG + 1];
    if (!hay_unidad()) {
        cbm_cierra();
        return 0;
    }
    if (!estado_abierto) {
        if (!abre(F_ESTADO, 15, "")) return 0;
        estado_abierto = 1;
        pl_estado(nada);                /* el saludo del encendido, 73 */
    }
    return 1;
}

void cbm_cierra(void) {
    if (estado_abierto) CLOSE(F_ESTADO);
    estado_abierto = 0;
}

unsigned char pl_abre(unsigned char modo, const char *nombre) {
    fin = 0;
    if (!abre_estado()) return 0;
    if (!abre(F_DATOS, modo == PL_DIRECTORIO ? 0 : 2, nombre)) {
        cbm_cierra();
        return 0;
    }
    return 1;
}

void pl_cierra(void) {
    CLRCHN();
    CLOSE(F_DATOS);
}

unsigned char pl_lee(char *d, unsigned char n) {
    unsigned char i = 0, c, st;
    if (fin) return 0;
    if (__kernel_call_failed(__chkin(F_DATOS))) {
        CLRCHN();
        fin = 1;
        return 0;
    }
    while (i < n) {
        c = CHRIN();
        st = READST();
        if (st & ~ST_FIN) {             /* error: ese byte no vale */
            fin = 1;
            break;
        }
        d[i++] = (char) c;
        if (st) {
            fin = 1;
            break;
        }
    }
    CLRCHN();
    return i;
}

unsigned char pl_escribe(const char *s, unsigned char n) {
    unsigned char bien;
    if (__kernel_call_failed(__chkout(F_DATOS))) {
        CLRCHN();
        return 0;
    }
    while (n--) CHROUT((unsigned char) *s++);
    bien = (READST() & 0x83) == 0;
    CLRCHN();
    return bien;
}

unsigned char pl_estado(char *msg) {
    unsigned char i = 0, c, st, num;
    if (!abre_estado() || __kernel_call_failed(__chkin(F_ESTADO))) {
        CLRCHN();
        cbm_cierra();
        *msg = '\0';
        return 255;
    }
    do {
        c = CHRIN();
        st = READST();
        if (c != 13 && st < 0x80 && i < PL_MSG) msg[i++] = (char) (c & 0x7f);
    } while (c != 13 && st == 0);
    CLRCHN();
    msg[i] = '\0';
    if (i < 2) {                        /* unidad apagada */
        cbm_cierra();
        return 255;
    }
    num = (unsigned char) ((msg[0] - '0') * 10 + (msg[1] - '0'));
    return num;
}
