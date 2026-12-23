#ifndef HELP_H
#define HELP_H

/* =========================================================================
 * MyLISP65 - Volcado de ficheros de texto a pantalla
 * =========================================================================
 * Portado de design/math65/help.c (7 sep 2026), con el mismo sistema de
 * marcas por linea. Las diferencias con el original son solo de fontaneria:
 * Math65 imprime por con_putchar() y su fputs_ascii() toma un argumento;
 * aqui se usa putchar() y fputs_ascii(s, stdout).
 *
 * POR QUE EL TEXTO VIVE EN EL DISCO Y NO EN EL BINARIO: la ventana de
 * programa son 40 959 bytes y el texto de ayuda de la version del Next son
 * ~2,5 KB de rodata. Sacarlo al disco cuesta el codigo de este fichero una
 * sola vez y deja que el texto crezca sin pagar ventana. El arte del banner
 * se saca por la misma razon, y de paso Dani puede editarlo sin recompilar.
 * ========================================================================= */

/* Vuelca un fichero de texto del disco a la pantalla, interpretando las
 * marcas de columna 0 (ver help.c). 'paginar' a 1 pausa cada
 * LINEAS_POR_PANTALLA lineas esperando una tecla; a 0 lo suelta de un
 * tiron (es lo que quiere el banner de arranque).
 *
 * Devuelve 1 si el fichero se abrio y se volco, 0 si no se pudo abrir.
 * NO imprime nada en caso de fallo: quien llama decide si avisa o si
 * dibuja un respaldo. */
int volcar_fichero(const char *nombre, int paginar);

/* Muestra HELP.INI paginado. Si no esta el fichero, lo dice; no se
 * inventa una ayuda reducida compilada. */
void help_mostrar(void);

/* Nombre del fichero de banner, en MAYUSCULAS porque asi lo guarda el DOS
 * de Commodore y asi lo manda fileio.c, sin traducir. Lo usa inicio.c. */
#define BANNER_FICHERO "BANNER.INI"

#endif
