#ifndef CORRIGE_H
#define CORRIGE_H
/* Ordenes del corrector. Llevan el cursor al problema y devuelven el mensaje. */
const char *c_todo(void);           /* desde el principio, hasta el primero */
const char *c_siguiente(void);      /* el siguiente; si se ha tocado el texto o
                                       el cursor, desde la expresion del cursor */
const char *c_expresion(void);      /* solo la expresion del cursor */
#endif
