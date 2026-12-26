#ifndef VISTA_H
#define VISTA_H
/* Pantalla: fila 0, barra de estado; ultima fila, mensajes; en medio, texto. */
#define NOMBRE_MAX 16
extern char v_nombre[NOMBRE_MAX + 1];       /* fichero; "" si no tiene */

void v_iniciar(void);
void v_repinta(void);       /* todo, desde cero */
void v_pinta(void);         /* lo que pida ed_ajusta(), barra y cursor */

void v_barra(void);         /* barra entera: ha cambiado el nombre */

/* Escribe v en decimal, sin el 0 final; devuelve donde acaba. */
char *v_numero(char *d, unsigned int v);

void v_mensaje(const char *s, unsigned char estilo);    /* "" = ayuda corta */

/* Pide una linea en la fila de mensajes. 0 si se cancela (flecha, ESC o STOP).
 * Solo admite caracteres de texto. */
unsigned char v_pide(const char *que, char *s, unsigned char max);
unsigned char v_confirma(const char *que);  /* 1 si se contesta que si */

/* Mientras dura algo: mensaje, y a su lado un numero que cambia. */
void v_progreso(const char *que, const char *nombre);
void v_cuenta(unsigned int n);

/* Lista para elegir, sobre el texto: n entradas de V_ENTRADA bytes (nombre
 * acabado en 0 y, en los dos ultimos, un numero). Devuelve la elegida o
 * V_NINGUNA; despues hay que llamar a v_repinta(). */
#define V_ENTRADA (NOMBRE_MAX + 3)
#define V_NINGUNA 0xffffu
unsigned int v_elige(const char *lista, unsigned int n, const char *pie);

void v_ayuda(void);

/* Estilo de cada caracter de un trozo de linea; *estado empieza en 0 al
 * principio de la linea y se conserva entre trozos. */
void v_colorea(const char *s, unsigned char *estilo, unsigned char n, unsigned char *estado);

/* Para componer un aviso; vale hasta que se ensena. */
extern char v_aviso[40];
#endif
