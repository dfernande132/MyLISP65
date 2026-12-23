#ifndef LOAD_H
#define LOAD_H

/* =========================================================================
 * MyLISP65 - (LOAD "fichero") (Etapa 6)
 * =========================================================================
 * Puerto de src/load.c de MyLISP_Next. La estructura es la misma -- un
 * bucle de LeerExpresionCompleta() sobre un lector de FICHERO en vez de
 * un lector de TECLADO -- pero la capa de E/S de debajo no tiene nada que
 * ver: alli era esxdos_f_open/f_read/f_close de z88dk, aqui es fileio.c
 * sobre el KERNAL (ver fileio.h y decisiones 7.1).
 *
 * El punto de llamada NO se escribe aqui: ya existe en eval_iterativo.c
 * desde la Etapa 3a, protegido con SIN_LOAD, y acepta las dos formas de
 * MYLISP.pas -- (LOAD "fichero") con cadena y (LOAD fichero) con simbolo,
 * el argumento sin evaluar en ambos casos.
 *
 * LO QUE DESAPARECE respecto al Next: el buffer de lectura de 512 bytes y
 * su rellenar_buffer(). CHRIN entrega un byte, asi que fichero_leer_linea()
 * sustituye a leer_linea_fichero() sin buffer intermedio ninguno.
 * ========================================================================= */

void DoLoad(const char *nombre);

#endif
