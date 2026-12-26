#ifndef PARSER_H
#define PARSER_H
/* MyEDIT: del parser solo se copia ContarParentesis (parentesis.c); el
 * recorrido de la expresion, sin celdas, esta en ../revisa.c. */
#define PROFUNDIDAD_MAXIMA 64
int ContarParentesis(const char *s);
#endif
