#ifndef TEXTO_H
#define TEXTO_H
/* Texto del editor: bufer de hueco. Las posiciones van de 0 a t_largo() y no
 * ven el hueco. Lineas separadas por LF (10). texto.c necesita memoria seguida y
 * a la vista; C128 y MEGA65 usan c128/texto128.c. */
typedef unsigned short pos_t;

void t_iniciar(char *memoria, pos_t capacidad);
pos_t t_largo(void);
pos_t t_libre(void);
unsigned char t_lee(pos_t p);                          /* 0 si p >= t_largo() */
unsigned char t_mete(pos_t p, const char *s, unsigned int n);  /* 0: no cabe */
void t_quita(pos_t p, pos_t n);
pos_t t_fin_linea(pos_t p);    /* el LF que cierra la linea de p, o t_largo() */
pos_t t_ini_linea(pos_t p);    /* primer caracter de la linea de p */

/* Trozo de texto seguido en memoria que empieza en p: devuelve donde y, en *n,
 * cuanto. Un port que no vea el texto directamente da una copia: de 512 bytes o
 * mas, salvo que el texto acabe antes. */
const char *t_tramo(pos_t p, pos_t *n);

/* Memoria sin usar, para algo de paso: cualquier cambio del texto, o t_tramo(),
 * la pisa. */
char *t_hueco(pos_t *n);

/* Copia desde p hasta 'max' caracteres, sin pasar del LF. Devuelve cuantos. */
unsigned char t_copia(pos_t p, char *d, unsigned char max);
#endif
