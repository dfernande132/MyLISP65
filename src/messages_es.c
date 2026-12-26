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

#include "messages.h"

/* Compilado CON --string-literals=shifted-petscii (ver Makefile). */

const char MSG_TITULO[]        = "  Un interprete LISP para el MEGA65";
const char MSG_VERSION[]       = "  Version 1.5.3 - Portado de MyLISP para Sinclair QL";
const char MSG_COPYRIGHT[]     = "  Desarrollado en 2026 por dfsantos";
const char MSG_INSTRUCCIONES[] = "  Escribe una linea y pulsa RETURN.";
const char MSG_ESCRIBE_BYE[]   = "  Escribe BYE para salir.";

const char MSG_PROMPT_REPL[]     = "> ";
const char MSG_PROMPT_CONTINUA[] = ".. ";
const char MSG_PROMPT_READ[]     = "? ";
const char MSG_HASTA_PRONTO[]    = "Hasta pronto.";

const char MSG_ERROR_LEXICO[]         = "ERROR LEXICO: ";
const char MSG_LEX_DESBORDAMIENTO[]    = "DESBORDAMIENTO";
const char MSG_EXPRESION_INCOMPLETA[] = "Falta )";
const char MSG_DEMASIADO_ANIDADO[]    = "Expresion demasiado anidada";
const char MSG_EVAL_DEMASIADO_ANIDADO[] = "ERR: EVAL demasiado anidado";


/* --- evaluador (Etapa 3a) --- */
const char MSG_SIMBOLO_NO_LIGADO[]        = "ERR: simbolo no ligado: ";
const char MSG_NO_APLICABLE[]             = "ERR: no aplicable";
const char MSG_ARGUMENTOS_INCORRECTOS[]   = "ERR: argumentos incorrectos";
const char MSG_REQUIERE_ARGUMENTOS[]      = "ERR: falta argumento";
const char MSG_DIVISION_CERO[]            = "ERR: division por cero";
const char MSG_DESBORDAMIENTO[]           = "ERR: desbordamiento";
const char MSG_TIPO_NO_EVALUABLE[]        = "ERR: tipo no evaluable";
const char MSG_ESPERABA_ENTERO[]          = "ERR: se esperaba entero";
const char MSG_LOAD_ESPERA_STRING[]       = "ERR: LOAD necesita nombre";
const char MSG_REQUIERE_LISTA[]           = "ERR: se esperaba lista";
const char MSG_ESPERABA_SIMBOLO[]         = "ERR: se esperaba simbolo/txt";
const char MSG_STATUS_HEAP[]              = "Heap: ";
const char MSG_STATUS_SIMBOLOS[]          = "Simbolos: ";
const char MSG_STATUS_STRINGS[]           = "Textos: ";
const char MSG_CLEAN_ANTES[]              = "GC antes: ";
const char MSG_CLEAN_DESPUES[]            = "GC despues: ";
const char MSG_STATUS_GC[]            = "GC: ";
const char MSG_STATUS_GC_ULTIMA[]     = " veces, ultima libero ";
const char MSG_STATUS_PICOS[]         = "picos: parser ";
const char MSG_STATUS_VIVAS[]  = "%, vivas ";
const char MSG_STATUS_TAREAS[] = " tareas ";
const char MSG_CLEAN_CELDAS[]  = " celdas (";
const char MSG_NEW_CONFIRMAR[]            = "Borrar todo? (s/n): ";
const char MSG_NEW_REINICIANDO[]          = "Reiniciando";
const char MSG_NEW_CANCELADO[]            = "Cancelado.";
const char MSG_NO_DISPONIBLE[]            = "no disponible aun (etapa 5)";

/* --- REPL (Etapa 4) --- */
const char MSG_EXPRESION_LARGA[] = "ERR: expresion demasiado larga";
const char MSG_RANDOM_RANGO[] = "ERR: RANDOM necesita un entero > 0";
const char MSG_FIN_ENTRADA[] = "ERR: fin de la entrada";
const char MSG_IO_ESPERA_NOMBRE[]     = "ERR: se esperaba un nombre de fichero (cadena)";
const char MSG_IO_NOMBRE_INVALIDO[]   = "ERR: nombre de fichero no valido";
const char MSG_IO_DISCO[]             = "ERR: error de disco";
const char MSG_SAVE_NO_CABE[]         = "ERR: no hay espacio en el disco";
const char MSG_RESTORE_SOLO_PROMPT[]  = "ERR: RESTORE solo funciona tecleado en el prompt";
const char MSG_IMAGEN_INVALIDA[]      = "ERR: no es una imagen valida";
const char MSG_IMAGEN_CORRUPTA[]      = "ERR: imagen corrupta; memoria reiniciada";
const char MSG_DIR_LIBRES[]           = " bloques libres";
const char MSG_IO_GUARDANDO[]         = "Guardando ";
const char MSG_IO_RECUPERANDO[]       = "Recuperando ";
const char MSG_IO_HECHO[]             = "Hecho.";

/* --- LOAD (Etapa 6) --- */
const char MSG_CARGANDO[]            = "Cargando ";
const char MSG_FICHERO_NO_ENCONTRADO[] = "ERR: fichero no encontrado: ";
const char MSG_PULSA_TECLA[]   = "-- pulsa una tecla --";
const char MSG_BANNER_RESPALDO[] = "  M Y L I S P 6 5";
const char MSG_CPU_PREFIJO[] = "  CPU: ";
const char MSG_CPU_VFAST[]   = "40.5 MHz (MEGA65 fast)";
const char MSG_CPU_FAST[]    = "3.5 MHz (C65 fast)";
const char MSG_CPU_LENTA[]   = "1 MHz (modo C64)";
const char MSG_CARGA_COMPLETADA[]    = "Carga completada.";
const char MSG_LOAD_ANIDADO[]        = "ERR: LOAD anidado";
const char MSG_NOMBRE_NO_SIMBOLO[] = "ERR: se esperaba un simbolo";
const char MSG_FORMA_INCORRECTA[] = "ERR: forma mal construida";
const char MSG_HEAP_LLENO[] = "ERR: memoria llena";
const char MSG_TABLA_LLENA[] = "ERR: tabla sym/str llena";
const char MSG_RECURSION_PROFUNDA[] = "ERR: recursion demasiado profunda";
