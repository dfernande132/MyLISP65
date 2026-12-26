#ifndef RAM_ALTA_H
#define RAM_ALTA_H
/* MyEDIT: sitio de los buferes del interprete (BUFFERS_ALTOS). LOAD lee cada
 * linea en uno y la une a otro, que copia a Line al acabar la expresion: hasta
 * entonces Line no se usa, asi que la linea leida va ahi. */
extern char rv_linea[501], rv_union[501];
#define LINE_RAM_BASE rv_linea
#define ENTRADAGEN_RAM_BASE rv_linea
#define BUFGEN_RAM_BASE rv_union
#endif
