#ifndef EDIT_H
#define EDIT_H
#include "texto.h"
/* Ordenes de edicion. No sabe nada de la maquina: cambia el texto y el cursor
 * y dice que hay que repintar. Lineas y columnas desde 0. */

extern pos_t ed_pos;            /* cursor */
extern pos_t ed_ini;            /* primer caracter de su linea */
extern unsigned int ed_lin;     /* su linea */
extern unsigned int ed_lineas;  /* lineas del texto (1 si esta vacio) */
extern unsigned char ed_cambiado;
extern unsigned int ed_version;  /* cambia cada vez que cambia el texto */

/* Ventana: primera linea visible (numero y posicion) y primera columna. */
extern unsigned int ed_vlin, ed_izq;
extern pos_t ed_vpos;
extern unsigned char ed_alto, ed_ancho;

#define ed_col() ((unsigned int) (ed_pos - ed_ini))

/* Que repintar, en orden creciente.
 * SUBE, BAJA: desplazar todo una fila y pintar la que entra; en SUBE, si
 *     *fila no es 0, tambien la anterior.
 * METE: hay una linea nueva detras de *fila: bajar las siguientes y pintar
 *     *fila y la nueva.
 * QUITA: ha desaparecido la linea siguiente a *fila: subir las de debajo y
 *     pintar *fila y la ultima. */
enum { PINTA_NADA, PINTA_SUBE, PINTA_BAJA, PINTA_LINEA, PINTA_METE, PINTA_QUITA, PINTA_DESDE, PINTA_TODO };

/* Pone la ventana donde se vea el cursor y devuelve uno de los de arriba. Se
 * puede llamar tras cada orden o tras varias. */
unsigned char ed_ajusta(unsigned char *fila);

void ed_nuevo(void);            /* vacia el texto */
void ed_cargado(void);          /* el texto se ha llenado por fuera: contar */

/* Escribir: 0 si no cabe (y no cambia nada). */
unsigned char ed_mete(char c);
unsigned char ed_intro(void);   /* salto con sangria */
void ed_borra_izq(void);
void ed_borra_der(void);

void ed_izquierda(void);
void ed_derecha(void);
void ed_arriba(void);
void ed_abajo(void);
void ed_pagina_arriba(void);
void ed_pagina_abajo(void);
void ed_inicio_linea(void);
void ed_fin_linea(void);
void ed_inicio(void);
void ed_fin(void);
void ed_va(pos_t p);
void ed_va_linea(unsigned int n);   /* desde 0; si no existe, la ultima */

/* Lineas enteras. Cortar o copiar varias seguidas las va sumando, hasta
 * pl_clip_max caracteres. */
unsigned char ed_corta(void);   /* 0: no cabe en el portapapeles; no borra */
unsigned char ed_copia(void);   /* y baja una linea */
unsigned char ed_pega(void);

/* Desde el caracter siguiente al cursor, dando la vuelta; no distingue
 * mayusculas. 0 si no esta. */
unsigned char ed_busca(const char *s);

/* Al parentesis pareja del que esta en el cursor o justo antes. 0 si no hay. */
unsigned char ed_pareja(void);

/* Comienzo de la expresion de p: la linea anterior mas cercana con '(' en la
 * primera columna, o el principio del texto. */
pos_t ed_ini_expresion(pos_t p);

/* Linea de p, que no puede estar detras del cursor. */
unsigned int ed_linea_de(pos_t p);
#endif
