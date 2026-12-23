#ifndef COLORS_H
#define COLORS_H

#include "consola.h"

/* =========================================================================
 * MyLISP65 - Color de pantalla (Etapa 0)
 * =========================================================================
 * Sustituye a src/colors.h de MyLISP_Next, que dependia de conio.h de
 * z88dk (textcolor()/textbackground()). Aqui no hay conio: el color de
 * texto en el MEGA65 se cambia mandando un BYTE DE CONTROL PETSCII por
 * la salida estandar, que el driver de pantalla del KERNAL interpreta
 * como "cambia de tinta" (mismo mecanismo que usa inicio.c de Math65).
 *
 * DECISION (Dani, 4 sep 2026): se mantienen los CUATRO ROLES de color de
 * MyLISP_Next (entrada / resultado / error / instrucciones) en vez de
 * adoptar las constantes TINTA_* de Math65. Motivo: repl.c, load.c y
 * eval.c del Next llaman a INK(COLOR_...) por todas partes -- conservar
 * los nombres deja esos tres ficheros portables sin tocar ni una sola
 * llamada, que es justo la superficie de error que interesa NO abrir.
 * Se paga con dos vocabularios de color entre los dos proyectos; es un
 * precio barato comparado con editar a mano decenas de llamadas en los
 * ficheros mas delicados del port.
 *
 * TEMA (fijado por Dani sobre Xemu real, 5 sep 2026): tema OSCURO, no la
 * base gris claro que se propuso al escribir este fichero. Fondo y borde
 * gris oscuro (indice 11, ver inicio.h), texto de entrada en verde
 * claro, resultados e informativos en azul claro, prompt en verde,
 * errores en rojo. Queda a mas distancia todavia de Math65 (gris claro
 * con acento azul) que la propuesta original, asi que el objetivo de
 * distinguir los dos binarios de un vistazo se cumple de sobra.
 *
 * VERIFICADO en Xemu (Dani, 5 sep 2026): las tintas de abajo se leen
 * bien sobre el fondo gris oscuro. La tabla indice->codigo ya venia
 * verificada aparte (colores/paleta.c de Math65, decisiones.md 3.26).
 * Los colores los eligio y ajusto Dani directamente sobre el emulador
 * -- si hay que tocar este fichero, partir SIEMPRE de la version que
 * hay en la carpeta, nunca de una copia anterior.
 * ========================================================================= */

/* Codigos de CONTROL PETSCII de tinta. OJO: NO son el indice de paleta
 * 0-15 (eso es lo que va a $D020/$D021, ver inicio.h) -- son bytes de
 * control distintos. 
 *
 *   indice:  0    1   2   3    4    5   6   7    8    9   10   11   12   13   14   15
 *   codigo: 144   5  28  159  156  30  31  158  129  149  150  151  152  153  154  155
 */
#define TINTA_NEGRO         144
#define TINTA_BLANCO          5
#define TINTA_ROJO           28
#define TINTA_CIAN          159
#define TINTA_ROSA          156
#define TINTA_VERDE          30
#define TINTA_AZUL           31
#define TINTA_AMARILLO      158
#define TINTA_NARANJA       129
#define TINTA_MARRON        149
#define TINTA_ROJO_CLARO    150
#define TINTA_GRIS_OSCURO   151
#define TINTA_GRIS_MEDIO    152
#define TINTA_VERDE_CLARO   153
#define TINTA_AZUL_CLARO    154
#define TINTA_GRIS_CLARO    155

/* INK(): equivalente al INK() de MyLISP_Next, pero sin conio. Se manda
 * el byte de control por putchar(), igual que hace inicio.c de Math65.
 *
 * NO existe PAPER(): el fondo no es un codigo de control, es el registro
 * $D021 del VIC-II, y se pone UNA sola vez al arrancar desde
 * mostrar_inicio() (inicio.c). El print_banner() de repl.c del Next
 * llamaba a PAPER(COLOR_FONDO) -- al portar repl.c en la Etapa 4, esa
 * llamada desaparece porque mostrar_inicio() ya lo hizo. */
#define INK(c) con_putchar((char)(c))

/* --- los cuatro roles de MyLISP, mas los del banner --- */
#define COLOR_ENTRADA     TINTA_BLANCO     /* 1.1: era VERDE_CLARO. 7.08 */
#define COLOR_RESULTADO   TINTA_VERDE_CLARO /* 1.1: era AZUL_CLARO (2.85). 5.78 */
/* CAMBIADO en design (6 sep 2026): era TINTA_ROJO.
 *
 * Ya no es una apuesta: la paleta entera esta MEDIDA sobre la captura
 * de la parte 1 de colores/paleta.prg. Contraste de la familia calida
 * sobre este fondo (gris oscuro, #505050):
 *
 *     rojo(2)        #F00000   1.81   <- lo que habia
 *     marron(9)      #A04000   1.24
 *     rosa(4)        #F000F0   2.29
 *     naranja(8)     #F06000   2.45
 *     rojo claro(10) #F07070   2.79
 *     AMARILLO(7)    #F0F000   6.59   <- el unico que pasa de 4.5
 *
 * Sobre este fondo solo hay CINCO tintas legibles en toda la paleta:
 * blanco 7.08, amarillo 6.59, verde claro 5.78, cian 5.65 y verde
 * 5.17. Ninguna otra llega a 4.5. La familia calida entera se cae
 * porque la luminancia percibida es 71.5% verde: rojo, rosa y marron
 * no tienen verde ninguno, y naranja y rojo claro tienen poco.
 * Amarillo es rojo + verde a tope, y por eso es el unico rojizo que
 * sobrevive.
 *
 * Como el verde claro y el verde ya son entrada y prompt, y el blanco
 * es subtitulo/instrucciones, el amarillo ademas no colisiona con
 * ningun otro rol de la pantalla.
 *
 * PUESTO EN ROJO CLARO A PETICION DE DANI (6 sep 2026) para verlo en
 * pantalla. Queda anotado que son 2.79 -- suspende el umbral de 4.5 y
 * esta a un punto escaso del rojo que habia. Si al verlo no convence,
 * la linea de amarillo esta justo debajo comentada. */
#define COLOR_ERROR       TINTA_ROJO_CLARO  /* mensajes de error -- 2.79 */
/* #define COLOR_ERROR    TINTA_AMARILLO */ /* alternativa medida: 6.59 */
#define COLOR_INSTRUC     TINTA_AZUL_CLARO        /* informativos: instrucciones, "cargando...", "adios" */
#define COLOR_PROMPT      TINTA_BLANCO      /* 1.1: era VERDE. Mismo tono que la entrada */
#define COLOR_TITULO      TINTA_AZUL_CLARO  /* 1.1: era VERDE_CLARO. Bloques "MYLISP" */

/* ---- AÑADIDO/CAMBIADO EN design (6 sep 2026), ver inicio.c ----
 *
 * COLOR_TITULO_ACENTO: segunda tinta del logo, para el "65". No es
 * decoracion: en un alfabeto de bloques de 5 filas la 'S' y el '5'
 * salen con el MISMO dibujo, y el cambio de tinta (mas el hueco de 3
 * columnas) es lo que separa la palabra de los digitos.
 *
 * COLOR_SUBTITULO: tinta fuerte para las lineas que hay que leer si o
 * si -- que es esto y como se sale. Blanco sobre el fondo gris oscuro
 * da contraste 7.08, el mejor de esta pantalla.
 *
 * COLOR_VERSION pasa de verde claro a GRIS CLARO: es metadato (etapa,
 * fecha) y no debe competir con el subtitulo. 3.72, legible y
 * deliberadamente secundario.
 *
 * COLOR_COPYRIGHT: ARREGLO. Estaba en TINTA_GRIS_OSCURO, que es el
 * indice 11... el MISMO que FONDO en inicio.h. Contraste 1.00: la
 * linea de copyright se estaba imprimiendo INVISIBLE. No se habia
 * visto porque la captura de referencia es de la Etapa 0, cuando esa
 * linea todavia no se dibujaba.
 *
 * NO se tocan COLOR_RESULTADO ni COLOR_INSTRUC (los dos en azul
 * claro, 2.85 sobre este fondo, el par mas flojo de la pantalla)
 * porque main.c, load.c y eval.c los usan y eso ya no es la pantalla
 * de arranque. Queda anotado como pendiente aparte. */
#define COLOR_TITULO_ACENTO TINTA_BLANCO    /* 1.1: era VERDE. Bloques "65" */
#define COLOR_SUBTITULO     TINTA_BLANCO      /* subtitulo e instrucciones */
#define COLOR_VERSION       TINTA_GRIS_CLARO  /* metadato: etapa y fecha */
#define COLOR_COPYRIGHT     TINTA_GRIS_CLARO  /* era GRIS_OSCURO = invisible */
#define COLOR_SEPARADOR   TINTA_AZUL_CLARO        

/* COLOR_CABECERA: cabeceras de categoria de HELP.INI (la marca '*' de
 * help.c). Rol NUEVO, no un alias de otro: tiene que destacar CONTRA el
 * cuerpo blanco del texto de ayuda, que es el trabajo contrario al de
 * COLOR_VERSION (metadato, que quiere ser mas callado que el cuerpo).
 * Verde claro, 5.78 sobre el fondo gris oscuro -- eleccion de Dani
 * (2 nov 2026) entre las tres tintas libres que pasan el umbral: cian
 * 5.65, verde claro 5.78 y amarillo 6.59. Coincide con COLOR_RESULTADO
 * a proposito: las dos cosas las dice el interprete. */
#define COLOR_CABECERA    TINTA_VERDE_CLARO

/* Resaltado momentaneo para errores lexicos, replicando el
 * ink(7)/.../ink(4) del Pascal original del QL. */
#define COLOR_ERROR_DESTACADO TINTA_AMARILLO /* 1.1: era BLANCO, que ahora
                                         * es tambien COLOR_ENTRADA -- el
                                         * resalte no resaltaba. 6.59 */

#endif
