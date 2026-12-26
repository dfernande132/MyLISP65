#ifndef DISCO_H
#define DISCO_H
/* Ordenes de disco, con sus preguntas. Devuelven el mensaje que hay que
 * enseñar como aviso, o 0 si han acabado bien o se han cancelado. */
const char *d_carga(void);
const char *d_guarda(unsigned char preguntar);  /* 1: pedir siempre nombre */

/* 1 si el fichero esta en el disco; si no, 0 y *queja dice por que. */
unsigned char d_existe(const char *nombre, const char **queja);
#endif
