#ifndef PLAT_H
#define PLAT_H
/* Capa de maquina. Cada port la implementa en su carpeta. */

/* Estilos; cada port decide los colores. */
enum { E_TEXTO, E_PARENTESIS, E_NUMERO, E_CADENA, E_COMENTARIO, E_BARRA, E_MENSAJE, E_ERROR, E_ESTILOS };

extern unsigned char pl_ancho, pl_filas;    /* de la pantalla */

void pl_iniciar(void);
void pl_terminar(void);                     /* deja la maquina para BASIC */

/* Memoria para el texto. */
char *pl_memoria(void);
unsigned int pl_memoria_bytes(void);

/* Portapapeles: memoria aparte, que no hace falta que se vea directamente. */
extern const unsigned int pl_clip_max;
void pl_clip_pon(unsigned int donde, char c);
void pl_clip_saca(char *d, unsigned int donde, unsigned char n);

/* Fila entera: n caracteres ASCII con su estilo y el resto en blanco. */
void pl_fila(unsigned char fila, const char *s, const unsigned char *estilo, unsigned char n);
/* Trozo de una fila, todo del mismo estilo. */
void pl_texto(unsigned char fila, unsigned char col, const char *s, unsigned char estilo);

/* Mueve una fila arriba o abajo el texto (hasta la fila pl_filas-2) a partir de
 * 'fila': al subir se pierde esa y se repite la ultima; al bajar, al reves. */
void pl_sube(unsigned char fila);
void pl_baja(unsigned char fila);

void pl_cursor(unsigned char fila, unsigned char col);
unsigned char pl_hay_tecla(void);
unsigned char pl_tecla(void);               /* espera, con el cursor parpadeando */

/* Tras pl_terminar(): deja escrito y tecleado lo que carga y arranca el
 * interprete en cuanto se vuelva a BASIC. pl_lisp es su nombre en el disco. */
extern const char pl_lisp[];
void pl_lanza(void);

/* Lo ultimo de main(): vuelve a BASIC, o no hace nada si basta con el return. */
void pl_vuelve(void);

/* ---- disco: unidad 8, un fichero abierto cada vez ---- */

/* Abre con el nombre tal cual va al DOS. 0 si no hay unidad. Que un fichero
 * no exista o ya este se sabe despues, con pl_estado(). */
enum { PL_DIRECTORIO, PL_LEER, PL_ESCRIBIR };
unsigned char pl_abre(unsigned char modo, const char *nombre);
unsigned char pl_lee(char *d, unsigned char n);     /* menos de n: se acabo */
unsigned char pl_escribe(const char *s, unsigned char n);   /* 0: error */
void pl_cierra(void);

/* Mensaje del DOS ("00, OK,00,00") en ASCII, hasta PL_MSG caracteres.
 * Devuelve su numero; de 20 en adelante es un error. 255: no hay unidad. */
#define PL_MSG 39
#define PL_ERROR 20
unsigned char pl_estado(char *msg);

/* Lo que devuelve pl_tecla(), ademas de los caracteres PETSCII. */
#define T_STOP 3
#define T_RETURN 13
#define T_ABAJO 17
#define T_HOME 19
#define T_DEL 20
#define T_ESC 27
#define T_DERECHA 29
#define T_ORDEN 95          /* flecha a la izquierda */
#define T_F1 133
#define T_F3 134
#define T_F5 135
#define T_F7 136
#define T_F2 137
#define T_F4 138
#define T_F6 139
#define T_F8 140
#define T_MRETURN 141       /* Mayus+RETURN */
#define T_ARRIBA 145
#define T_CLR 147           /* Mayus+HOME */
#define T_INST 148          /* Mayus+DEL */
#define T_IZQUIERDA 157
#endif
