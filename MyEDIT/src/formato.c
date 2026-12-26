#include "formato.h"

static unsigned char tras_cr;

void fm_empezar(void) { tras_cr = 0; }

unsigned int fm_byte(unsigned char c) {
    if (c == 0) return FM_NADA;     /* t_lee() usa el 0 como final */
    if (c == 10 && tras_cr) {
        tras_cr = 0;
        return FM_NADA;
    }
    tras_cr = (c == 13);
    if (c == 13) return 10;
    if (c == 9 || c == 0xa0) return ' ';
    if (c >= 0xc1 && c <= 0xda) return c - 0x80;
    return c;
}

unsigned char fm_tecla(unsigned char c) {
    if (c >= 0x41 && c <= 0x5a) return c + 0x20;     /* sin Mayus: minuscula */
    if (c >= 0xc1 && c <= 0xda) return c - 0x80;     /* con Mayus */
    if (c == 0xa0) return ' ';
    if ((c >= 0x20 && c <= 0x40) || c == 0x5b || c == 0x5d || c == 0x5e) return c;
    return 0;
}
