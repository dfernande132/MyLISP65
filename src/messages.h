#ifndef MESSAGES_H
#define MESSAGES_H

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
 * MyLISP65 - Mensajes de texto (solo para MOSTRAR en pantalla).
 *
 * Mismo patron que MyLISP_Next y que Math65: aqui solo se DECLARAN;
 * messages_es.c y messages_en.c dan el valor, cada uno en su idioma, y
 * el Makefile decide cual se enlaza en tiempo de COMPILACION (LANG),
 * nunca en tiempo de ejecucion.
 *
 * DECISION (Dani, 4 sep 2026): LANG por defecto = en, igual que Math65
 * (decisiones.md 3.31 de ese proyecto). Coherente con que las palabras
 * del propio lenguaje (DEFUN, COND, LOAD) son inglesas.
 *
 * IMPORTANTE: estas cadenas son solo para mostrar, NUNCA para comparar
 * contra la entrada del usuario. Los dos .c que las definen se compilan
 * CON --string-literals=shifted-petscii, asi que sus bytes no son ASCII
 * estandar. Para palabras que se comparan, ver commands.h.
 *
 * Esta es la lista MINIMA de la Etapa 0. Crece por etapas; los mensajes
 * del Next (MSG_EXPRESION_LARGA, MSG_FICHERO_NO_ENCONTRADO, ...) se van
 * trayendo segun se porte el modulo que los usa, no antes.
 * ------------------------------------------------------------------- */

/* --- banner (Etapa 0) --- */
extern const char MSG_TITULO[];         /* linea bajo el arte ASCII */
extern const char MSG_VERSION[];        /* linea de version/etapa */
extern const char MSG_COPYRIGHT[];
extern const char MSG_INSTRUCCIONES[];  /* que hacer */
extern const char MSG_ESCRIBE_BYE[];    /* como salir */

/* --- REPL (Etapa 0) --- */
extern const char MSG_PROMPT_REPL[];     /* "> "  */
extern const char MSG_PROMPT_CONTINUA[]; /* ".. " -- entrada multilinea, Etapa 4 */
extern const char MSG_PROMPT_READ[];     /* "? "  -- (READ) y (READ-LINE), 1.5 */
extern const char MSG_HASTA_PRONTO[];

/* --- errores de lexer/parser (Etapa 2) ---
 * Nombres y textos tomados de messages.h/messages_en.c de MyLISP_Next,
 * salvo MSG_DEMASIADO_ANIDADO, que no existe alli: es el mensaje del
 * guard de profundidad, una pieza NUEVA que exige la pila hardware de
 * 256 bytes del 6502 (ver parser.h). */
extern const char MSG_ERROR_LEXICO[];
extern const char MSG_LEX_DESBORDAMIENTO[]; /* entero fuera de rango */
extern const char MSG_EXPRESION_INCOMPLETA[];
extern const char MSG_DEMASIADO_ANIDADO[];
/* Etapa 8: guard de REENTRADA del evaluador. Mensaje propio y no el
 * de arriba a proposito -- con el mismo texto para los dos no se
 * podria distinguir "el parser se ha quedado sin niveles" de "el
 * evaluador se ha reentrado demasiadas veces", que son fallos
 * distintos y se arreglan en sitios distintos. */
extern const char MSG_EVAL_DEMASIADO_ANIDADO[];


/* --- evaluador (Etapa 3a) ---
 * Nombres y textos de messages.h/messages_en.c de MyLISP_Next.
 * MSG_NO_DISPONIBLE es nuevo: lo usa el stub de (CLEAN) mientras el GC
 * no exista (Etapa 5). */
extern const char MSG_SIMBOLO_NO_LIGADO[];
extern const char MSG_NO_APLICABLE[];
extern const char MSG_ARGUMENTOS_INCORRECTOS[];
extern const char MSG_REQUIERE_ARGUMENTOS[];
extern const char MSG_DIVISION_CERO[];
/* Etapa 8: hasta entonces la aritmetica desbordaba EN SILENCIO, en
 * enteros y en todo. Con racionales el riesgo se dispara (sumar dos
 * fracciones multiplica denominadores), asi que se detecta y se dice. */
extern const char MSG_DESBORDAMIENTO[];
extern const char MSG_TIPO_NO_EVALUABLE[];
extern const char MSG_ESPERABA_ENTERO[];
extern const char MSG_LOAD_ESPERA_STRING[];
extern const char MSG_REQUIERE_LISTA[];
extern const char MSG_ESPERABA_SIMBOLO[];
extern const char MSG_STATUS_HEAP[];
extern const char MSG_STATUS_SIMBOLOS[];
extern const char MSG_STATUS_STRINGS[];
extern const char MSG_CLEAN_ANTES[];
extern const char MSG_CLEAN_DESPUES[];

/* Los imprime (STATUS), no el GC: el recolector automatico es mudo y
 * estos dos numeros son la unica forma de ver que ha corrido. Ver
 * decisiones 7.15. */
extern const char MSG_STATUS_GC[];
extern const char MSG_STATUS_GC_ULTIMA[];
/* Etapa 8: picos de profundidad de las cuatro rutas acotadas. Es lo
 * que permite calibrar los topes con un numero medido en vez de a
 * ojo, y lo que contesta si la pila de tareas necesita las 8192
 * entradas que tiene reservadas. */
extern const char MSG_STATUS_PICOS[];

/* 1.1: estos cuatro estaban escritos a pelo en eval.c, en espanol, y por
 * tanto salian en espanol TAMBIEN en la compilacion inglesa. Detectado en
 * una captura de pantalla de la 1.1, no por el codigo. */
extern const char MSG_STATUS_VIVAS[];
extern const char MSG_STATUS_TAREAS[];
extern const char MSG_CLEAN_CELDAS[];
extern const char MSG_NEW_CONFIRMAR[];
extern const char MSG_NEW_REINICIANDO[];
extern const char MSG_NEW_CANCELADO[];
extern const char MSG_NO_DISPONIBLE[];

/* --- REPL (Etapa 4) --- */
extern const char MSG_EXPRESION_LARGA[];
extern const char MSG_RECURSION_PROFUNDA[];
extern const char MSG_TABLA_LLENA[];
extern const char MSG_HEAP_LLENO[];
extern const char MSG_FORMA_INCORRECTA[];
extern const char MSG_NOMBRE_NO_SIMBOLO[];
extern const char MSG_RANDOM_RANGO[];
extern const char MSG_FIN_ENTRADA[];
extern const char MSG_IO_ESPERA_NOMBRE[];
extern const char MSG_IO_NOMBRE_INVALIDO[];
extern const char MSG_IO_DISCO[];
extern const char MSG_SAVE_NO_CABE[];
extern const char MSG_RESTORE_SOLO_PROMPT[];
extern const char MSG_IMAGEN_INVALIDA[];
extern const char MSG_IMAGEN_CORRUPTA[];
extern const char MSG_DIR_LIBRES[];
extern const char MSG_IO_GUARDANDO[];
extern const char MSG_IO_RECUPERANDO[];
extern const char MSG_IO_HECHO[];

/* --- LOAD (Etapa 6) ---
 * Los tres primeros son los de load.c de MyLISP_Next, con los mismos
 * nombres. MSG_LOAD_ANIDADO es NUEVO: el Next no lo necesitaba porque
 * tampoco protegia contra LOAD anidado -- ver el guard de load.c. */
extern const char MSG_CARGANDO[];
extern const char MSG_FICHERO_NO_ENCONTRADO[];

/* 1.1: paginador de help.c y respaldo del banner cuando falta
 * BANNER.INI (inicio.c). */
extern const char MSG_PULSA_TECLA[];
extern const char MSG_BANNER_RESPALDO[];

/* 1.1: linea de velocidad de CPU en el arranque. Tres cadenas y no una
 * sola con el numero dentro, porque el modo se LEE del hardware: no se
 * da por supuesto que estemos a 40,5 MHz. */
extern const char MSG_CPU_PREFIJO[];
extern const char MSG_CPU_VFAST[];
extern const char MSG_CPU_FAST[];
extern const char MSG_CPU_LENTA[];
extern const char MSG_CARGA_COMPLETADA[];
extern const char MSG_LOAD_ANIDADO[];

/* Los mensajes de eco de la Etapa 0 (MSG_ECO_ETAPA0/MSG_ECO_CHARS) se
 * retiran aqui: main.c ya no devuelve la linea por pantalla, la evalua.
 * Cumplieron su funcion -- verificar la cadena teclado -> ASCII ->
 * pantalla antes de que existiera ningun lexer. */

#endif
