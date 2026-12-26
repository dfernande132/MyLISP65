#ifndef FORMATO_H
#define FORMATO_H
/* Lo que entra en el texto, venga del disco o del teclado, es ASCII con LF. */

/* Un byte de un fichero. Devuelve el caracter que hay que guardar o
 * FM_NADA (el LF de un CR+LF, o un 0). Acepta LF, CR y CR+LF; TAB y Mayus+Espacio
 * pasan a espacio; las mayusculas PETSCII, a ASCII. El resto no se toca. */
#define FM_NADA 0xff00u
void fm_empezar(void);
unsigned int fm_byte(unsigned char c);

/* Una tecla (PETSCII) que se escribe en el texto; 0 si no es de texto. */
unsigned char fm_tecla(unsigned char c);
#endif
