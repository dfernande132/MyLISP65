#ifndef COMMANDS_H
#define COMMANDS_H

/* NOTA (5 sep 2026): los comentarios de mas abajo que hablan de
 * "--string-literals=shifted-petscii", de "este fichero SI/NO lleva el
 * flag" o de separar literales por proposito describen un esquema que
 * YA NO SE USA. El flag se retiro de todo el proyecto: ahora TODOS los
 * literales son ASCII real y la traduccion a pantalla ocurre una sola
 * vez, en tiempo de ejecucion, en fputs_ascii(). El motivo y el bug que
 * lo provoco estan en decisiones_mylisp65.md 3.8/3.9. Se dejan esos
 * comentarios porque explican POR QUE cada fichero esta partido como
 * esta (la separacion entre datos y presentacion sigue siendo buena
 * idea), pero su premisa sobre los flags ya no vale. */

/* -------------------------------------------------------------------------
 * MyLISP65 - Palabras de comando que se COMPARAN contra la entrada.
 *
 * Este fichero se compila SIN --string-literals=shifted-petscii, para que
 * "BYE" se quede en ASCII real de verdad.
 *
 * Motivo (decisiones.md de Math65, seccion 3.8): el buffer de entrada,
 * despues de pasar por petscii_input_to_ascii(), contiene ASCII real. Si
 * CMD_BYE viniera de un fichero compilado CON el flag, sus bytes serian
 * los que hacen falta para DIBUJARSE bien con la fuente "shifted" -- no
 * ASCII real -- y la comparacion dejaria de reconocer la entrada.
 *
 * Ojo a la diferencia con MyLISP_Next: alli "BYE" se comparaba dentro de
 * es_comando_salida() en repl.c, con un literal suelto. Aqui no puede
 * ser un literal suelto en un fichero de presentacion.
 * ------------------------------------------------------------------- */
extern const char *CMD_BYE;
extern const char *CMD_HELP;

/* -------------------------------------------------------------------------
 * es_comando_bye()
 * ---------------------------------------------------------------------
 * Devuelve 1 si la linea (ya en ASCII real) es el comando de salida,
 * comparando SIN distinguir mayusculas de minusculas.
 *
 * Por que insensible a mayusculas, y por que eso NO es una decision
 * nueva de este port: es lo que hacia es_comando_salida() en repl.c de
 * MyLISP_Next (pasaba la linea a mayusculas antes del strcmp), y encaja
 * con el comportamiento del propio LENGUAJE -- el lexer de MyLISP pasa
 * TODO nombre de simbolo a mayusculas (lexer.c linea 181 del Next), asi
 * que (defun f (x) ...) y (DEFUN F (X) ...) son el mismo programa.
 * Replicarlo es portar; no replicarlo seria cambiar el lenguaje.
 *
 * Diferencia deliberada con Math65, que SI exige "BYE" exacto y por
 * tanto obliga a pulsar SHIFT (su decisiones.md 3.2 descarto
 * explicitamente la insensibilidad a mayusculas). Los dos proyectos
 * hacen cosas distintas aqui a proposito, porque sus lenguajes son
 * distintos.
 *
 * Vive en commands.c, y no en main.c, por una razon tecnica concreta:
 * pasar a mayusculas necesita comparar contra 'a' y 'z', y main.c se
 * compila CON el flag PETSCII -- esos dos literales de caracter saldrian
 * traducidos y la comparacion fallaria en silencio (misma familia de bug
 * que decisiones.md 3.4/3.19 de Math65).
 * ------------------------------------------------------------------- */
int es_comando_bye(const char *linea);

/* 1.1: igual que es_comando_bye(), para la palabra HELP. Quien la
 * atiende es main.c, no este fichero: commands.c compara, no actua. */
int es_comando_help(const char *linea);

#endif
