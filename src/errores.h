#ifndef ERRORES_H
#define ERRORES_H

/* =========================================================================
 * MyLISP65 - Presentacion de mensajes de error (Etapa 4)
 * =========================================================================
 * UN solo sitio decide como se ve un error. No existe en MyLISP_Next, y
 * se anade porque el port heredo de el TRES formas distintas de pintar
 * un error, conviviendo en el mismo binario:
 *
 *   1. parser.c, el simbolo no ligado de eval.c y eval_iterativo.c:
 *        INK(COLOR_ERROR_DESTACADO) -> mensaje -> INK(COLOR_ERROR)
 *      o sea, el mensaje en BLANCO y la tinta se queda en rojo despues.
 *   2. main.c (texto sobrante tras la expresion):
 *        INK(COLOR_ERROR) -> mensaje -> INK(COLOR_ENTRADA)
 *      el mensaje en ROJO.
 *   3. La mayoria de los builtins de eval.c: NINGUNA llamada a INK.
 *      El mensaje sale con la tinta que hubiera puesta, que tras evaluar
 *      es COLOR_ENTRADA -- VERDE en el tema actual.
 *
 * En el Next eso pasaba desapercibido: el fondo era negro, la tinta de
 * entrada blanca, y COLOR_ERROR_DESTACADO tambien blanco -- los casos 1
 * y 3 se veian igual. Con el tema oscuro de MyLISP65 (entrada en verde
 * claro) la diferencia salta a la vista, y Dani la detecto en la primera
 * sesion interactiva de la Etapa 4.
 *
 * REGLA UNICA, sin excepciones: todo mensaje de error se pinta en
 * COLOR_ERROR y devuelve la tinta a COLOR_ENTRADA al terminar. Quien
 * quiera avisar de algo llama aqui y no toca INK por su cuenta.
 *
 * COLOR_ERROR_DESTACADO se queda definido en colors.h (es fichero de
 * Dani) pero deja de usarse: era el "resaltado momentaneo" que replicaba
 * el ink(7)/.../ink(4) del Pascal del QL, y no encaja con un esquema de
 * un solo color por categoria.
 * ========================================================================= */

/* Mensaje de error suelto, con su salto de linea. */
void mostrar_error(const char *msg);

/* Mensaje de error seguido de un DATO de tiempo de ejecucion (el nombre
 * del simbolo no ligado, el token que fallo). El dato va por
 * fputs_ascii() igual que el mensaje: desde que se retiro el flag
 * PETSCII (decisiones 3.11) los dos son ASCII real y se traducen igual. */
void mostrar_error_dato(const char *msg, const char *dato);

#endif
