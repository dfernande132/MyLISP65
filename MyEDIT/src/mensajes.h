#ifndef MENSAJES_H
#define MENSAJES_H
/* Textos de pantalla, en ASCII: mensajes_en.c o mensajes_es.c. Los de una
 * linea, hasta 39 caracteres; los de la ayuda, 23 lineas. */
#define VERSION "1.1"
extern const char MSG_SIN_NOMBRE[], MSG_AYUDA_CORTA[], MSG_AYUDA[], MSG_PULSA_TECLA[];
extern const char MSG_ORDEN[], MSG_ORDEN_NO[], MSG_LLENO[], MSG_CLIP_LLENO[];
extern const char MSG_LINEA[], MSG_BUSCAR[], MSG_NO_ESTA[], MSG_SIN_PAREJA[], MSG_DESCARTAR[];
extern const char MSG_CARGAR[], MSG_GUARDAR[], MSG_CARGANDO[], MSG_GUARDANDO[], MSG_LEYENDO[];
extern const char MSG_CARGADO[], MSG_GUARDADO[], MSG_NOMBRE_MAL[], MSG_SIN_UNIDAD[], MSG_NO_CABE[];
extern const char MSG_A_MEDIAS[], MSG_SIN_LSP[], MSG_VACIO[], MSG_SIN_SITIO[], MSG_REEMPLAZAR[], MSG_ELEGIR[], MSG_ESCRITURA[];
extern const char MSG_REVISANDO[], MSG_PARADO[], MSG_BIEN[], MSG_NO_MAS[], MSG_EXPR_BIEN[];
extern const char MSG_FALTA_PAR[], MSG_PISTA[], MSG_COMILLAS[], MSG_SOBRA[], MSG_LEXICO[];
extern const char MSG_PROFUNDA[], MSG_EXPR_LARGA[], MSG_LINEA_LARGA[], MSG_CADENA_CORTADA[], MSG_SIMBOLO_CORTADO[];
extern const char MSG_QUOTE_SOLO[], MSG_NO_LISP[];
extern const char MSG_LEX_DESBORDAMIENTO[];
#define MSG_LETRA_SI MENSAJES_LETRA_SI
#ifdef IDIOMA_ES
#define MENSAJES_LETRA_SI 's'
#else
#define MENSAJES_LETRA_SI 'y'
#endif
#endif
