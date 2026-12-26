/* plat_m65.c - capa de maquina de MEGA65. La pantalla es la que este activa al
 * arrancar (80x25, 80x50 o 40x25): se pregunta a la VIC-IV donde esta. */
#include <string.h>
#include "../plat.h"
#include "../cbm/disco_cbm.h"

#define BYTE(d) (*(volatile unsigned char *) (d))
#define GETIN ((unsigned char (*)(void)) 0xffe4)
#define CHROUT ((void (*)(unsigned char)) 0xffd2)
#define CUADROS BYTE(0xd7fa)

unsigned char pl_ancho = 80, pl_filas = 25;
unsigned char v65_ancho;                    /* pl_ancho, para pantalla65.s */

/* El texto, en el banco 5; al C le llega como direccion dentro de el. */
extern void b1_iniciar(void);
char *pl_memoria(void) { b1_iniciar(); return (char *) 0x0100; }
unsigned int pl_memoria_bytes(void) { return 0xfe00u; }

/* El portapapeles, en el banco 4, detras de la pantalla de 80x50 ($40800). */
#define CLIP 0x42000UL
const unsigned int pl_clip_max = 0xe000u;
extern __zpage unsigned long lejos;
extern void lejos_pon(unsigned char c);
extern void lejos_trae(unsigned char n, char *d);
void pl_clip_pon(unsigned int donde, char c) { lejos = CLIP + donde; lejos_pon((unsigned char) c); }
void pl_clip_saca(char *d, unsigned int donde, unsigned char n) { lejos = CLIP + donde; lejos_trae(n, d); }

/* pantalla65.s */
extern __zpage unsigned long zpan, zcol;
extern void v65_fila(unsigned char n, const char *s, const unsigned char *estilo);
extern void v65_trozo(unsigned char n, const char *s, unsigned char color, unsigned char inverso);
extern void dma_va(const unsigned char *lista);
extern void nmi_nada(void);

unsigned char codigo[128];                  /* ASCII -> codigo de pantalla */
const unsigned char tinta[E_ESTILOS] = { 1, 7, 3, 10, 13, 14, 15, 7 };      /* los de C64 */

static unsigned long pantalla, color;
static unsigned int cur;                    /* celda del cursor */
static unsigned char borde, fondo, nmi_b, nmi_a, tinta_previa, minusculas, letra[3];

/* Teclas de funcion: como en C128, BASIC les pone textos en $1000 (aqui, 16
 * largos y, seguidos, los textos). Se cambian por un codigo cada una: F1-F14,
 * HELP y MAYUS+RUN/STOP. 1 no hace nada. */
#define TEXTOS_F ((unsigned char *) 0x1000)
static const unsigned char tecla_f[16] = { T_F1, T_F2, T_F3, T_F4, T_F5, T_F6, T_F7, T_F8, 1, 1, 1, 1, 1, 1, T_F1, T_STOP };
static unsigned char textos_f[32];

/* El DOS cambia el puntero de la letra ($D068-$D06A) al abrir y en los errores:
 * se repone antes de escribir un texto y de esperar una tecla. */
static void pon_letra(void) {
    BYTE(0xd068) = 0x00;
    BYTE(0xd069) = 0xd8;
    BYTE(0xd06a) = 0x02;
}

void pl_iniciar(void) {
    unsigned char c;
    BYTE(0xd02f) = 0x47;                    /* registros de la VIC-IV a la vista */
    BYTE(0xd02f) = 0x53;
    pl_ancho = BYTE(0xd031) & 0x80 ? 80 : 40;
    v65_ancho = pl_ancho;
    pl_filas = BYTE(0xd07b) == 49 ? 50 : 25;
    pantalla = BYTE(0xd060) | (unsigned int) BYTE(0xd061) << 8;
    pantalla |= (unsigned long) BYTE(0xd062) << 16;
    color = 0xff80000UL + (BYTE(0xd064) | (unsigned int) BYTE(0xd065) << 8);
    letra[0] = BYTE(0xd068);
    letra[1] = BYTE(0xd069);
    letra[2] = BYTE(0xd06a);
    minusculas = BYTE(0xd018) & 2;
    borde = BYTE(0xd020);
    fondo = BYTE(0xd021);
    tinta_previa = BYTE(0xf1);
    CHROUT(14);                             /* minusculas */
    CHROUT(11);                             /* y que no cambien con MEGA */
    CHROUT(147);
    pon_letra();
    BYTE(0xd020) = 15;
    BYTE(0xd021) = 11;
    nmi_b = BYTE(0x0318);                   /* RESTORE no hace nada */
    nmi_a = BYTE(0x0319);
    BYTE(0x0318) = (unsigned char) (unsigned int) nmi_nada;
    BYTE(0x0319) = (unsigned char) ((unsigned int) nmi_nada >> 8);
    memcpy(textos_f, TEXTOS_F, 32);
    for (c = 0; c < 16; c++) {
        TEXTOS_F[c] = 1;
        TEXTOS_F[16 + c] = tecla_f[c];
    }
    for (c = 0; c < 128; c++) {
        if (c < 32 || c > 'z' || c == 96) codigo[c] = 102;      /* no imprimible */
        else if (c >= 'a') codigo[c] = c - 96;
        else if (c >= 'A' && c <= 'Z') codigo[c] = c;
        else codigo[c] = c & 0x3f;
        if (c == '[' || c == ']' || c == '^' || c == '_' || c == '\\') codigo[c] = c - 64;
    }
}

void pl_terminar(void) {
    cbm_cierra();
    memcpy(TEXTOS_F, textos_f, 32);
    BYTE(0x0318) = nmi_b;
    BYTE(0x0319) = nmi_a;
    BYTE(0xd020) = borde;
    BYTE(0xd021) = fondo;
    CHROUT(12);
    if (!minusculas) CHROUT(142);
    BYTE(0xf1) = tinta_previa;
    CHROUT(147);
    BYTE(0xd068) = letra[0];
    BYTE(0xd069) = letra[1];
    BYTE(0xd06a) = letra[2];
}

const char pl_lisp[] = "MYLISP65";

/* RUN"..." carga y arranca; basta un RETURN en el bufer. */
void pl_lanza(void) {
    static const char a[] = "\r\rRUN\"", b[] = "\"\023";
    const char *p;
    for (p = a; *p; p++) CHROUT((unsigned char) *p);
    for (p = pl_lisp; *p; p++) CHROUT((unsigned char) *p);
    for (p = b; *p; p++) CHROUT((unsigned char) *p);
    BYTE(0x2b0) = 13;
    BYTE(0xd0) = 1;
}

/* ---- pantalla ---- */

static unsigned int donde(unsigned char fila) { return (unsigned int) fila * pl_ancho; }

void pl_fila(unsigned char fila, const char *s, const unsigned char *estilo, unsigned char n) {
    unsigned int d = donde(fila);
    zpan = pantalla + d;
    zcol = color + d;
    v65_fila(n, s, estilo);
}

void pl_texto(unsigned char fila, unsigned char col, const char *s, unsigned char estilo) {
    unsigned char n = (unsigned char) strlen(s);
    unsigned int d = donde(fila) + col;
    if (n > pl_ancho - col) n = pl_ancho - col;
    if (n == 0) return;
    pon_letra();
    zpan = pantalla + d;
    zcol = color + d;
    v65_trozo(n, s, tinta[estilo], estilo == E_BARRA ? 0x80 : 0);
}

/* Lista de DMA: megabytes de origen y destino, orden (0x30: de atras adelante),
 * cuantos, origen, destino y, a cero, lo que no se usa. */
static unsigned char lista[18];
static void mueve(unsigned long de, unsigned long a, unsigned int n, unsigned char orden) {
    lista[0] = 0x0b;                        /* formato F018B */
    lista[1] = 0x80;
    lista[2] = (unsigned char) (de >> 20);
    lista[3] = 0x81;
    lista[4] = (unsigned char) (a >> 20);
    lista[6] = orden;
    lista[7] = (unsigned char) n;
    lista[8] = (unsigned char) (n >> 8);
    lista[9] = (unsigned char) de;
    lista[10] = (unsigned char) (de >> 8);
    lista[11] = (unsigned char) (de >> 16) & 15;
    lista[12] = (unsigned char) a;
    lista[13] = (unsigned char) (a >> 8);
    lista[14] = (unsigned char) (a >> 16) & 15;
    dma_va(lista);
}

static void desplaza(unsigned char fila, unsigned char baja) {
    unsigned int d = donde(fila), n;
    unsigned char orden = 0;
    if (fila >= pl_filas - 2) return;
    n = donde(pl_filas - 2) - d;
    if (baja) {                             /* se copia desde el ultimo byte */
        d += n - 1;
        orden = 0x30;
        mueve(pantalla + d, pantalla + d + pl_ancho, n, orden);
        mueve(color + d, color + d + pl_ancho, n, orden);
    } else {
        mueve(pantalla + d + pl_ancho, pantalla + d, n, orden);
        mueve(color + d + pl_ancho, color + d, n, orden);
    }
}

void pl_sube(unsigned char fila) { desplaza(fila, 0); }
void pl_baja(unsigned char fila) { desplaza(fila, 1); }

void pl_cursor(unsigned char fila, unsigned char col) { cur = donde(fila) + col; }

/* ---- teclado ---- */

/* Las de funcion no pasan por el bufer: su texto pendiente se cuenta en $D1. */
unsigned char pl_hay_tecla(void) { return BYTE(0xd0) | BYTE(0xd1); }

unsigned char pl_tecla(void) {
    unsigned char k, t0, debajo, fase = 0xff, f;
    char c;
    pon_letra();
    lejos = pantalla + cur;
    lejos_trae(1, &c);
    debajo = (unsigned char) c;
    t0 = CUADROS;
    do {
        f = CUADROS - t0;
        f &= 0x20;
        if (f != fase) {
            fase = f;
            lejos_pon(f ? debajo : debajo ^ 0x80);
        }
        k = GETIN();
    } while (k == 0);
    lejos_pon(debajo);
    return k;
}
