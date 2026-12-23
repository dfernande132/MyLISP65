#ifndef FILEIO_H
#define FILEIO_H

/* =========================================================================
 * MyLISP65 - Lectura de ficheros por KERNAL (Etapa 6)
 * =========================================================================
 * Sustituye a la capa esxdos_f_open()/esxdos_f_read()/esxdos_f_close()
 * que usaba load.c en MyLISP_Next (arch/zxn/esxdos.h de z88dk). Aqui no
 * hay esxdos: se habla con las rutinas de fichero del KERNAL de los
 * Commodore por direccion fija, misma tecnica que input.c ya usa para
 * GETIN ($FFE4) y que el propio MEGA65-SDK usa para CHROUT (ver
 * contrib/MEGA65-SDK/src/stub_write.c).
 *
 * POR QUE UN FICHERO PROPIO Y NO fopen()/fgets() NI open()/read()
 * -----------------------------------------------------------------------
 * Las tres rutas existen y funcionan; se eligio esta (decision de Dani,
 * 5 sep 2026) por tres razones medidas, no por gusto:
 *
 *   1. SIN BUFFER DE LECTURA. esxdos_f_read() y read() son APIs de
 *      BLOQUE: hay que darles un buffer y trocearlo a mano -- por eso
 *      load.c del Next tenia TAM_BUFFER_LECTURA 512 y su
 *      rellenar_buffer(). CHRIN devuelve UN byte, asi que ese buffer
 *      desaparece entero. Importa: freeSpace (0x1600-0x1eff, solo BSS)
 *      esta al 86,5% y 512 bytes mas no caben ahi.
 *   2. REUTILIZABLE POR Math65 TAL CUAL. Math65 purgo stdio completo en
 *      su Fase 2 (decisiones.md 3.114 de ese proyecto: 2388 bytes de
 *      streamlist.o + la cadena de streams + los stubs KERNAL de
 *      fichero). Cualquier cosa construida sobre fopen() seria
 *      inutilizable alli. Este fichero no depende de stdio.
 *   3. COSTE. Las cuatro rutinas auxiliares del SDK que hacen falta
 *      (kernal.o: __set_filename, __set_logical_file, __chkin, __chkout)
 *      suman 4 secciones minusculas y ya se enlazan en parte. No se
 *      reimplementan aqui: SETNAM y SETLFS pasan argumentos en los
 *      registros A/X/Y y eso NO se puede hacer con un puntero a funcion
 *      desde C -- de ahi que se usen las del SDK, que son las cuatro
 *      lineas de ensamblador de contrib/MEGA65-SDK/src/kernal.s.
 *
 * UN SOLO FICHERO ABIERTO A LA VEZ. Es lo que heredamos: load.c del
 * Next tenia un unico 'handle_actual' global. No es una limitacion
 * nueva de este modulo, y basta para (LOAD "..."), que no es recursivo
 * en CAS.LSP.
 *
 * EL CANAL DE ENTRADA SE ABRE Y SE CIERRA EN CADA LECTURA, no se deja
 * activo entre lineas. Motivo concreto: CHKIN redirige la ENTRADA, y
 * GETIN ($FFE4, el que usa input.c para el teclado) lee del canal de
 * entrada activo igual que CHRIN. Si el fichero se quedara enganchado
 * como canal, cualquier lectura de teclado entre linea y linea leeria
 * del fichero. La salida a pantalla no se ve afectada (CHKIN no toca el
 * canal de SALIDA), asi que imprimir resultados entre lineas es seguro.
 * ========================================================================= */

/* Numero de dispositivo. NO hay valor por defecto en este fichero a
 * proposito: cual es el correcto en el MEGA65 (8 = unidad de disquete /
 * imagen D81, 12 = tarjeta SD FAT32 interna, la que usa DLOAD "X",U12)
 * es justo lo que mide la sonda file_test.c. Hasta que ese numero este
 * medido en Xemu, quien llame decide. */
#define FICHERO_DISPOSITIVO_D81  8
#define FICHERO_DISPOSITIVO_SD  12

/* Abre 'nombre' para lectura en 'dispositivo'. Devuelve 1 si se abrio
 * bien, 0 si no (fichero inexistente, dispositivo ausente, etc.).
 *
 * 'nombre' se manda al DOS TAL CUAL, byte a byte, sin traducir: los
 * nombres del directorio son PETSCII, y para las letras mayusculas
 * PETSCII y ASCII coinciden numericamente ($41-$5A). O sea que un
 * literal ASCII en mayusculas ya es el nombre correcto. Convertir a
 * mayusculas lo que venga del usuario NO se hace aqui -- es politica de
 * quien llama (load.c), no del mecanismo. */
int fichero_abrir(const char *nombre, unsigned char dispositivo);

/* Lee un byte crudo del fichero abierto. Devuelve 1 si hay byte, 0 si
 * se acabo (EOF) o hubo error. Abre y cierra el canal de entrada en
 * cada llamada -- correcto pero lento; es para la sonda, no para el
 * camino de LOAD, que usa fichero_leer_linea(). */
int fichero_leer_byte(unsigned char *destino);

/* Lee una linea (sin el terminador) en 'destino', hasta 'max'
 * caracteres. Devuelve 1 si hay linea, 0 si se acabo la entrada.
 * Firma compatible con LectorLinea (entrada_multilinea.h), que es
 * exactamente para lo que existe.
 *
 * Acepta los TRES terminadores posibles sin distinguir procedencia:
 * LF (10, ficheros creados en PC/Unix -- CAS.LSP es asi, medido),
 * CR (13, convenio Commodore) y CR+LF. No se da por hecho ninguno. */
int fichero_leer_linea(char *destino, int max);

/* Cierra el fichero abierto. Seguro de llamar aunque no haya ninguno. */
void fichero_cerrar(void);

/* Ultimo valor devuelto por READST ($FFB7), el registro de estado del
 * KERNAL. Los bits que importan aqui: 0x40 = EOF, 0x02 = error de
 * lectura, 0x80 = dispositivo no presente. Lo publica la sonda para
 * poder diagnosticar un fallo de apertura sin adivinar. */
unsigned char fichero_ultimo_estado(void);

/* ---- v1.5: ficheros binarios, directorio y escritura (io.c) ---- */

/* Como fichero_abrir() pero con la direccion secundaria a elegir: 2 es un
 * fichero de datos; 0 con el nombre "$" lee el directorio. */
int fichero_abrir_sec(const char *nombre, unsigned char dispositivo,
                      unsigned char secundaria);

/* Lector anidado: para leer otro fichero (directorio, imagen) mientras un LOAD
 * tiene el suyo abierto. Siempre por pares: apilar, abrir/leer, desapilar
 * (que cierra el anidado y deja el del LOAD como estaba). */
void fichero_apilar(void);
void fichero_desapilar(void);

/* Lee hasta 'n' bytes SIN interpretar nada (a diferencia de
 * fichero_leer_linea). Devuelve cuantos entrego; menos de 'n' = fin de
 * fichero o error. Un solo CHKIN/CLRCHN por llamada. */
unsigned int fichero_leer_bloque(unsigned char *destino, unsigned int n);

/* Abre para ESCRIBIR. 'nombre_dos' va tal cual al DOS, o sea con el
 * prefijo y el sufijo ya puestos: "@0:NOMBRE,S,W" (sustituye si existe).
 * Fichero logico aparte (3), asi que puede coexistir con uno de lectura. */
int fichero_escribir_abrir(const char *nombre_dos);

/* Escribe 'n' bytes. Devuelve 1 si el bus no dio error. */
int fichero_escribir(const unsigned char *origen, unsigned int n);

/* Cierra el fichero de escritura y lee el canal de errores del DOS.
 * Devuelve 1 si el DOS dice OK (codigo < 20), 0 si no. Es la UNICA forma
 * de enterarse de disco lleno, disco protegido, etc. */
int fichero_escribir_cerrar(void);

/* Cierra el canal de errores si quedo abierto. Se llama al salir. */
void fichero_fin(void);

#endif
