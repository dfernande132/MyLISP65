#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <calypsi/intrinsics6502.h>
#include "fileio.h"

/* =========================================================================
 * Rutinas del KERNAL usadas aqui. Todas por direccion fija, igual que
 * KERNAL_GETIN en input.c y CHROUT en stub_write.c del SDK.
 *
 *   $FFBA SETLFS   fichero logico / dispositivo / direccion secundaria
 *   $FFBD SETNAM   nombre de fichero (longitud + puntero)
 *   $FFC0 OPEN     abre el fichero logico ya preparado
 *   $FFC3 CLOSE    cierra el fichero logico
 *   $FFC6 CHKIN    hace de ese fichero el canal de ENTRADA
 *   $FFCC CLRCHN   devuelve los canales a teclado/pantalla
 *   $FFCF CHRIN    lee un byte del canal de entrada
 *   $FFB7 READST   registro de estado del KERNAL
 *
 * SETLFS y SETNAM NO se pueden llamar con un puntero a funcion desde C:
 * esperan sus argumentos en los registros A/X/Y y Calypsi no tiene
 * ensamblador en linea. Para esas dos se usan las envolturas del propio
 * MEGA65-SDK (contrib/MEGA65-SDK/src/kernal.s), declaradas aqui con la
 * MISMA firma que su lib.h interno -- la firma es lo que fija en que
 * registro entra cada argumento, asi que se copia literal, no se
 * reescribe. Lo mismo con __chkin.
 * ========================================================================= */

extern void    __set_filename(const char *, uint8_t len);
extern uint8_t __set_logical_file(uint8_t fd, uint8_t device,
                                  uint8_t secondary);

/* Las que usan la ROM de $C000 pasan por rom_c000.s (decisiones 10.7). */
extern bool          k_open(void);
extern void          k_close(uint8_t fd);
extern bool          k_chkin(uint8_t fd);
extern unsigned char k_chrin(void);
extern void          k_clrchn(void);
extern unsigned char k_readst(void);
extern bool          k_chkout(uint8_t fd);
extern void          k_chrout(unsigned char c);

#define KERNAL_OPEN    k_open
#define KERNAL_CLOSE   k_close
#define KERNAL_CLRCHN  k_clrchn
#define KERNAL_CHRIN   k_chrin
#define KERNAL_READST  k_readst

/* Bits de READST que nos interesan. */
#define ST_EOF               0x40
#define ST_ERROR_LECTURA     0x02
#define ST_DISPOSITIVO_AUSENTE 0x80

/* Fichero logico y direccion secundaria. El 2 es el convenio de toda la
 * vida en Commodore para leer un fichero de datos: la secundaria 0 esta
 * reservada para LOAD y la 1 para SAVE, cualquier otra (2-14) abre un
 * canal de datos normal. */
#define FICHERO_LOGICO_BASE    2
#define FICHERO_LOGICO_ANIDADO 4
#define DIRECCION_SECUNDARIA 2

static unsigned char logico = FICHERO_LOGICO_BASE;   /* el del lector actual */
static unsigned char estado_ultimo = 0;
static int hay_fichero_abierto = 0;
static char nombre_fijo[32];
static int agotado = 0;   /* 1 tras la lectura que devolvio el ultimo byte */

/* Byte leido por la sonda de apertura y todavia sin entregar. Ver
 * fichero_abrir(). */
static unsigned char byte_adelantado = 0;
static int hay_byte_adelantado = 0;

/* =========================================================================
 * EL KERNAL MUEVE EL PUNTERO DE FUENTE DEL VIC-IV. Medido, no supuesto
 * (decisiones 7.10): fotografiando los once registros de video antes y
 * despues de abrir un fichero que NO existe, cambia UN solo byte:
 *
 *     antes    D018=26 D030=64 D031=e0  D060..63=00 08 00 00  D068..6A=00 d8 02
 *     despues  D018=26 D030=64 D031=e0  D060..63=00 08 00 00  D068..6A=00 18 02
 *
 * $D069 pasa de $d8 a $18: el puntero de FUENTE salta de $02D800 (la de
 * minusculas, la que pone mega65_set_lowercase_charset()) a $021800. Ni
 * el puntero de PANTALLA ($D060-$D063) ni $D018 se tocan.
 *
 * Sintoma: toda la pantalla se redibuja con glifos equivocados PERO
 * CONSERVANDO LOS COLORES -- la RAM de color es independiente del puntero
 * de fuente. Parece un programa descarrilado y no lo es. Es lo que llevaba
 * dos sesiones dando "pantallas de basura" imposibles de explicar, y lo
 * que hacia que las sondas aisladas no lo reprodujeran nunca: ninguna
 * llamaba a mega65_set_lowercase_charset(), asi que no tenian fuente
 * propia que perder.
 *
 * SE GUARDAN Y RESTAURAN LOS TRES BYTES REALES, no se llama a
 * mega65_set_lowercase_charset(). Dos motivos: (a) este fichero tiene que
 * poder reutilizarlo Math65, que elige su propia fuente, y los arneses,
 * que puede que no elijan ninguna -- restaurar lo que hubiera es correcto
 * en los tres casos; (b) asi fileio.c no depende de petscii_display.c.
 *
 * NO hace falta el "knock" de $D02F ($47/$53) para escribirlos: el
 * diagnostico de la 7.10 los leyo y los escribio sin el y la pantalla se
 * recupero. Medido tambien.
 *
 * DONDE se protege: solo en fichero_abrir() y fichero_cerrar(), que son
 * las que van al nivel de ORDEN del DOS. El camino de lectura NO se
 * protege, y eso tambien esta medido: (LOAD "cas.lsp") lee 10250 bytes
 * seguidos sin corromper la pantalla ni una vez. Protegerlo byte a byte
 * costaria seis accesos a registro por cada byte del fichero a cambio de
 * nada demostrable.
 * ========================================================================= */
static unsigned char fuente_guardada[3];

static void fuente_guardar(void) {
    fuente_guardada[0] = *(volatile unsigned char *)0xD068UL;
    fuente_guardada[1] = *(volatile unsigned char *)0xD069UL;
    fuente_guardada[2] = *(volatile unsigned char *)0xD06AUL;
}

static void fuente_restaurar(void) {
    *(volatile unsigned char *)0xD068UL = fuente_guardada[0];
    *(volatile unsigned char *)0xD069UL = fuente_guardada[1];
    *(volatile unsigned char *)0xD06AUL = fuente_guardada[2];
}

unsigned char fichero_ultimo_estado(void) {
    return estado_ultimo;
}

/* El DOS lee el nombre con la ROM puesta: si estuviera en cstack ($C000)
 * leeria ROM. Se copia fuera. */
static int poner_nombre(const char *nombre) {
    if (strlen(nombre) >= sizeof(nombre_fijo)) {
        return 0;
    }
    strcpy(nombre_fijo, nombre);
    __set_filename(nombre_fijo, (uint8_t)strlen(nombre_fijo));
    return 1;
}

int fichero_abrir_sec(const char *nombre, unsigned char dispositivo,
                      unsigned char secundaria) {
    if (hay_fichero_abierto) {
        fichero_cerrar();
    }

    estado_ultimo = 0;
    agotado = 0;

    fuente_guardar();

    __set_logical_file(logico, dispositivo, secundaria);
    if (!poner_nombre(nombre)) {
        fuente_restaurar();
        return 0;
    }

    /* __kernel_call_failed() es un intrinseco de Calypsi
     * (calypsi/intrinsics6502.h) que mira el acarreo despues de la
     * llamada al KERNAL. Se usa igual que en stub_open.c del SDK, que
     * es de donde viene el patron -- no es invencion nuestra. */
    if (__kernel_call_failed(KERNAL_OPEN())) {
        estado_ultimo = KERNAL_READST();
        KERNAL_CLOSE(logico);
        fuente_restaurar();
        return 0;
    }
    /* Cuanto antes, mejor: restaurar al final de la funcion dejaria un
     * fogonazo visible de pantalla corrupta mientras se hace el resto. */
    fuente_restaurar();

    estado_ultimo = KERNAL_READST();
    if (estado_ultimo != 0) {
        KERNAL_CLOSE(logico);
        fuente_restaurar();
        return 0;
    }

    /* =====================================================================
     * SONDA DE UN BYTE. Ni el acarreo ni READST detectan un fichero que no
     * existe -- esto esta MEDIDO en la maquina, no supuesto
     * (mylisp65_kernal_probe_noexiste.prg, decisiones 7.10):
     *
     *     dev 8, NOEXISTE.TXT  ->  OPEN FALLO=000,  ST TRAS OPEN=000
     *                              primer CHRIN: BYTE=000, ST=066
     *
     * O sea: en Commodore el DOS ACEPTA el OPEN de un fichero inexistente
     * y guarda el error en su canal de error (secundario 15), que nadie
     * consulta. El unico sitio donde el fallo aparece es el PRIMER CHRIN,
     * con ST=066 = 0x40 (EOF) | 0x02 (error de lectura).
     *
     * Sin esta sonda, fichero_abrir() devolvia 1 para un fichero que no
     * existe y el que llamaba seguia adelante como si nada. El
     * _Stub_open() del SDK tiene exactamente la misma debilidad (comprueba
     * solo READST) -- de ahi venia el patron copiado.
     *
     * Se lee un byte y se GUARDA para entregarlo en la primera lectura de
     * verdad, en vez de cerrar y reabrir: cuesta una variable y no una
     * ronda mas de OPEN/CLOSE por el bus.
     *
     * CASO SIN PROBAR, anotado en vez de dado por hecho: un fichero de
     * CERO bytes. Ahi el primer CHRIN deberia dar ST=0x40 sin el 0x02, y
     * este codigo entregaria un byte basura como si fuera contenido. No se
     * ha medido; ni PRUEBA.TXT ni CAS.LSP son vacios. Si algun dia importa,
     * se mide antes de tocar nada.
     * ===================================================================== */
    hay_byte_adelantado = 0;

    if (__kernel_call_failed(k_chkin(logico))) {
        estado_ultimo = KERNAL_READST();
        KERNAL_CLRCHN();
        KERNAL_CLOSE(logico);
        fuente_restaurar();
        return 0;
    }

    byte_adelantado = KERNAL_CHRIN();
    estado_ultimo = KERNAL_READST();
    KERNAL_CLRCHN();

    if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
        KERNAL_CLOSE(logico);
        fuente_restaurar();
        return 0;   /* no existe, o no se puede leer */
    }

    hay_byte_adelantado = 1;
    if (estado_ultimo & ST_EOF) {
        agotado = 1;   /* fichero de un solo byte: ese byte ya esta leido */
    }

    hay_fichero_abierto = 1;
    return 1;
}

int fichero_abrir(const char *nombre, unsigned char dispositivo) {
    return fichero_abrir_sec(nombre, dispositivo, DIRECCION_SECUNDARIA);
}

void fichero_cerrar(void) {
    fuente_guardar();
    KERNAL_CLRCHN();
    KERNAL_CLOSE(logico);
    fuente_restaurar();
    hay_fichero_abierto = 0;
    agotado = 0;
    hay_byte_adelantado = 0;
}

/* Nucleo compartido por las dos funciones publicas de lectura: activa el
 * canal, lee UN byte, lee el estado y suelta el canal.
 *
 * Devuelve 1 si '*destino' trae un byte valido, 0 si no hay mas.
 *
 * SOBRE EL BYTE QUE ACOMPANA AL EOF -- esto es exactamente lo que la
 * sonda file_test.c tiene que medir, no algo que aqui se de por sabido:
 * el convenio Commodore es que CHRIN marca ST=0x40 (EOI) AL DEVOLVER EL
 * ULTIMO BYTE, no en la llamada siguiente, y el bucle de lectura de
 * stub_read.s del propio SDK almacena el byte y solo DESPUES mira el
 * estado -- o sea, se queda con el. Aqui se hace lo mismo (se devuelve
 * el byte y se marca 'agotado' para que la proxima llamada corte). Si
 * la sonda demostrara lo contrario, el arreglo es una linea: devolver 0
 * en vez de 1 en la rama de EOF. Descartarlo por error solo se notaria
 * en un fichero cuya ultima linea no acabe en salto de linea. */
static int leer_byte_bruto(unsigned char *destino) {
    unsigned char c;

    /* El byte que leyo la sonda de apertura se entrega aqui. Va ANTES de
     * mirar 'agotado' a proposito: en un fichero de un solo byte la sonda
     * ya dejo agotado=1, y ese byte sigue siendo valido. */
    if (hay_byte_adelantado) {
        hay_byte_adelantado = 0;
        *destino = byte_adelantado;
        return 1;
    }

    if (!hay_fichero_abierto || agotado) {
        return 0;
    }

    /* Un error de disco tambien mueve el puntero de fuente al leer. */
    fuente_guardar();
    if (__kernel_call_failed(k_chkin(logico))) {
        estado_ultimo = KERNAL_READST();
        KERNAL_CLRCHN();
        fuente_restaurar();
        agotado = 1;
        return 0;
    }

    c = KERNAL_CHRIN();
    estado_ultimo = KERNAL_READST();
    KERNAL_CLRCHN();
    fuente_restaurar();

    if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
        agotado = 1;
        return 0;
    }

    *destino = c;

    if (estado_ultimo & ST_EOF) {
        agotado = 1;   /* este byte SI vale; el siguiente ya no */
    }
    return 1;
}

int fichero_leer_byte(unsigned char *destino) {
    return leer_byte_bruto(destino);
}

int fichero_leer_linea(char *destino, int max) {
    int j = 0;
    unsigned char c;

    destino[0] = '\0';

    if (!hay_fichero_abierto) {
        return 0;
    }

    while (leer_byte_bruto(&c)) {
        if (c == 10 || c == 13) {
            /* Terminador. CR+LF se resuelve solo: el LF que venga
             * detras abre la linea siguiente, que sale vacia, y el
             * acumulador de entrada_multilinea.c ignora las vacias. */
            destino[j] = '\0';
            return 1;
        }

        if (j < max - 1) {
            destino[j++] = (char)c;
        }
        /* si la linea es mas larga que 'max' se trunca en silencio; el
         * aviso de longitud lo da LeerExpresionCompleta(), que compara
         * contra MAXLEN por su cuenta */
    }

    destino[j] = '\0';
    return (j > 0) ? 1 : 0;   /* ultima linea sin salto final */
}

/* Lector ANIDADO (v1.5). SAVE y DIR pueden ejecutarse DENTRO de un LOAD, que
 * tiene su fichero abierto: leer el directorio con el mismo fichero logico
 * lo cerraria y la carga acabaria en silencio. fichero_apilar() guarda el
 * estado del lector (el fichero del LOAD sigue abierto en el KERNAL) y pasa
 * a otro fichero logico; fichero_desapilar() cierra el anidado y lo
 * restaura. Un solo nivel de anidamiento. */
static unsigned char pila_logico, pila_estado, pila_byte;
static int pila_abierto, pila_agotado, pila_hay_byte;

void fichero_apilar(void) {
    pila_logico = logico;
    pila_estado = estado_ultimo;
    pila_byte = byte_adelantado;
    pila_abierto = hay_fichero_abierto;
    pila_agotado = agotado;
    pila_hay_byte = hay_byte_adelantado;
    logico = FICHERO_LOGICO_ANIDADO;
    hay_fichero_abierto = 0;
    agotado = 0;
    hay_byte_adelantado = 0;
}

void fichero_desapilar(void) {
    fichero_cerrar();   /* el anidado */
    logico = pila_logico;
    estado_ultimo = pila_estado;
    byte_adelantado = pila_byte;
    hay_fichero_abierto = pila_abierto;
    agotado = pila_agotado;
    hay_byte_adelantado = pila_hay_byte;
}

/* v1.5. Lectura de bytes sin interpretar. Misma mecanica que
 * leer_linea_real(): primero el byte de la sonda, luego un solo CHKIN para
 * todo el bloque, y EOF = ST 0x40 AL DEVOLVER el ultimo byte (ese byte
 * vale). */
unsigned int fichero_leer_bloque(unsigned char *destino, unsigned int n) {
    unsigned int j = 0;
    unsigned char c;

    if (!hay_fichero_abierto) {
        return 0;
    }
    if (hay_byte_adelantado && n > 0) {
        hay_byte_adelantado = 0;
        destino[j++] = byte_adelantado;
    }
    if (!agotado && j < n) {
        fuente_guardar();
        if (__kernel_call_failed(k_chkin(logico))) {
            estado_ultimo = KERNAL_READST();
            KERNAL_CLRCHN();
            fuente_restaurar();
            agotado = 1;
            return j;
        }
        while (j < n) {
            c = KERNAL_CHRIN();
            estado_ultimo = KERNAL_READST();
            if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
                agotado = 1;
                break;
            }
            destino[j++] = c;
            if (estado_ultimo & ST_EOF) {
                agotado = 1;
                break;
            }
        }
        KERNAL_CLRCHN();
        fuente_restaurar();
    }
    return j;
}

/* ---- escritura (v1.5) ---------------------------------------------------
 * Fichero logico 3, secundaria 3. El canal de SALIDA solo esta activo
 * durante cada fichero_escribir(): CHKOUT redirige CHROUT, y entre llamada
 * y llamada hay que poder pintar por pantalla. */
#define ESCRITURA_LOGICO      3
#define ESCRITURA_SECUNDARIA  3
#define CANAL_ERRORES        15

int fichero_escribir_abrir(const char *nombre_dos) {
    fuente_guardar();
    __set_logical_file(ESCRITURA_LOGICO, FICHERO_DISPOSITIVO_D81,
                       ESCRITURA_SECUNDARIA);
    if (!poner_nombre(nombre_dos) ||
        __kernel_call_failed(KERNAL_OPEN()) || KERNAL_READST() != 0) {
        KERNAL_CLOSE(ESCRITURA_LOGICO);
        fuente_restaurar();
        return 0;
    }
    fuente_restaurar();
    return 1;
}

int fichero_escribir(const unsigned char *origen, unsigned int n) {
    unsigned int i;
    unsigned char st;

    fuente_guardar();
    if (__kernel_call_failed(k_chkout(ESCRITURA_LOGICO))) {
        KERNAL_CLRCHN();
        fuente_restaurar();
        return 0;
    }
    for (i = 0; i < n; i++) {
        k_chrout(origen[i]);
    }
    st = KERNAL_READST();
    KERNAL_CLRCHN();
    fuente_restaurar();
    return (st & (ST_DISPOSITIVO_AUSENTE | 0x03)) == 0;
}

static unsigned char canal_errores_abierto = 0;

/* Al salir del interprete: el canal de errores se deja abierto durante la
 * sesion (ver fichero_escribir_cerrar) y se cierra aqui. */
void fichero_fin(void) {
    if (canal_errores_abierto) {
        fuente_guardar();
        KERNAL_CLOSE(CANAL_ERRORES);
        fuente_restaurar();
        canal_errores_abierto = 0;
    }
}

int fichero_escribir_cerrar(void) {
    unsigned char d0, d1;
    int ok = 0;

    fuente_guardar();
    KERNAL_CLOSE(ESCRITURA_LOGICO);

    /* Canal de errores del DOS: "00, OK,00,00". Se abre UNA vez y no se
     * cierra: cerrar el 15 cierra en la unidad todos los ficheros, incluido
     * el de un LOAD en curso. Se lee el mensaje entero, hasta el CR. */
    if (!canal_errores_abierto) {
        __set_logical_file(CANAL_ERRORES, FICHERO_DISPOSITIVO_D81, CANAL_ERRORES);
        if (poner_nombre("") && !__kernel_call_failed(KERNAL_OPEN())) {
            canal_errores_abierto = 1;
        }
    }
    if (canal_errores_abierto &&
        !__kernel_call_failed(k_chkin(CANAL_ERRORES))) {
        d0 = KERNAL_CHRIN();
        /* codigos 00-19 son informativos; 20 en adelante, error */
        ok = (d0 == '0' || d0 == '1');
        do {
            d1 = KERNAL_CHRIN();
        } while (d1 != 13 && KERNAL_READST() == 0);
    }
    KERNAL_CLRCHN();
    fuente_restaurar();
    return ok;
}
