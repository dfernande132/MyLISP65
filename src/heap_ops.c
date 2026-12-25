#include <string.h>
#include "heap_ops.h"
#include "attic.h"

/* =========================================================================
 * Puerto de src/heap_ops.c de MyLISP_Next. Ver heap_ops.h para las tres
 * diferencias de mecanismo y para la lista de decisiones del lenguaje
 * que se replican tal cual.
 *
 * El mecanismo de acceso (struct de celda + puntero __huge + tablas
 * colocadas detras del array de celdas con direcciones calculadas) esta
 * copiado de hito2/heap.c de Math65, que ya funciona en Xemu -- no se
 * ha inventado nada nuevo aqui, por indicacion expresa de Dani.
 * ========================================================================= */

/* Las direcciones vienen de attic.h, que encadena todas las zonas con
 * sus tamanos -- antes se recalculaban aqui y en otros dos ficheros por
 * separado (ver la cabecera de attic.h). */

/* ---- Formato de celda: 8 bytes, tag + mark + payload compartido ----
 *
 * El original empaquetaba a mano en un unsigned char[8]: tag en [0],
 * payload en [1..6], marca en [7]. Aqui es un struct, asi que la marca
 * queda en el byte 1 en vez del 7. Ese cambio es INVISIBLE: ningun
 * modulo fuera de este fichero depende de la posicion de un byte
 * concreto -- todos pasan por los accesores.
 *
 * Que todos los miembros de 16 bits de la union empiecen en el mismo
 * offset es lo que hace que los accesores sigan siendo tag-agnosticos,
 * igual que cuando leian bytes[1..2] sin mirar el tag:
 *   - GetCar()/GetSymIdx()/GetStrIdx() leen el mismo sitio.
 *   - TRAT usa par.car para apuntar a su par interno.
 *   - TFREE usa par.cdr como enlace de la lista de libres, exactamente
 *     donde lo ponia el original (offset 3 = posicion del cdr).
 *
 * Calypsi no alinea ni mete padding por defecto (decisiones.md 1.4.2 de
 * Math65), asi que esto deberian ser 8 bytes exactos -- pero se
 * comprueba con heap_tam_celda() en el arnes de pruebas en vez de
 * asumirlo. */
typedef struct {
    unsigned char tag;
    unsigned char mark;
    union {
        long  int_val;      /* TINT */
#ifndef MYLISP_SIN_FLOTANTES
        float float_val;    /* TFLOAT (4 bytes en Calypsi, eran 6 en z88dk) */
#endif
        struct {
            CellIdx car;
            CellIdx cdr;
        } par;              /* TPAIR; TRAT usa solo car; TFREE usa cdr */
        struct {
            CellIdx params;
            CellIdx cuerpo;
            CellIdx entorno;
        } closure;          /* TCLOSURE -- tres CellIdx, 6 bytes justos */
        CellIdx sym_idx;    /* TSYM */
        CellIdx str_idx;    /* TSTRING */
        unsigned char raw[6];
    } payload;
} Cell;

#define HEAP_PTR ((Cell __huge *) ATTIC_HEAP)

/* ---- Tabla de strings: justo detras del array de celdas ----
 * Sin union de reutilizacion, a diferencia de Math65: en MyLISP los
 * huecos de strtab no se reciclan uno a uno, los compacta el GC
 * (CompactarStrtab, Etapa 5). */
typedef struct {
    char texto[MAXSTRLEN + 1];
} StrSlot;

#define STRTAB_PTR ((StrSlot __huge *) ATTIC_STRTAB)

/* ---- Tabla de simbolos: justo detras de la de strings ----
 * Solo el nombre. A diferencia de Math65, NO guarda la CellIdx
 * canonica: en MyLISP el interning es por nombre -> indice, y la celda
 * la crea MakeSym() aparte (ver heap_ops.h). */
typedef struct {
    char nombre[SYMLEN + 1];
} SymSlot;

#define SYMTAB_PTR ((SymSlot __huge *) ATTIC_SYMTAB)

/* Centinela de "no hay siguiente" en la lista de libres. NO puede ser 0
 * como en Math65: aqui la celda 0 es NIL_CELL, una celda real. */
#define FREELIST_NONE ((CellIdx)0xFFFFU)

unsigned int nsyms = 0;
unsigned int nstrs = 0;

CellIdx NIL_CELL;
int ErrorFlag = 0;
int HeapError = 0;
unsigned char HeapCausa = 0;

static CellIdx freelist = FREELIST_NONE;
static CellIdx nextfree = 0;
static long celdasLibres = 0;   /* contador O(1) de celdas en freelist */

/* ---- tablas: copia byte a byte entre memoria normal y Attic RAM ----
 * strcpy/strncpy no valen sobre un puntero __huge (esperan un puntero
 * normal), asi que se copia a mano. Mismo patron que usa Math65 en
 * heap_new_symbol()/heap_get_symbol_name(). */

void SymtabGet(unsigned int i, char destino[SYMLEN + 1]) {
    unsigned int j = 0;
    while (j < SYMLEN && SYMTAB_PTR[i].nombre[j] != '\0') {
        destino[j] = SYMTAB_PTR[i].nombre[j];
        j++;
    }
    destino[j] = '\0';
}

void StrtabGet(unsigned int i, char destino[MAXSTRLEN + 1]) {
    unsigned int j = 0;
    while (j < MAXSTRLEN && STRTAB_PTR[i].texto[j] != '\0') {
        destino[j] = STRTAB_PTR[i].texto[j];
        j++;
    }
    destino[j] = '\0';
}

void StrtabPut(unsigned int i, const char origen[MAXSTRLEN + 1]) {
    unsigned int j = 0;
    while (j < MAXSTRLEN && origen[j] != '\0') {
        STRTAB_PTR[i].texto[j] = origen[j];
        j++;
    }
    STRTAB_PTR[i].texto[j] = '\0';
}

void heap_ops_init(void) {
    nsyms = 0;
    nstrs = 0;
    ErrorFlag = 0;
    HeapError = 0;
    HeapCausa = 0;
    freelist = FREELIST_NONE;
    nextfree = 0;
    celdasLibres = 0;

    /* NIL_CELL es la PRIMERA celda entregada, o sea el indice 0 -- igual
     * que en el original. No es un centinela: es una celda TNIL de
     * verdad, que el evaluador compara por identidad. */
    NIL_CELL = NewCell();
    HEAP_PTR[NIL_CELL].tag = TNIL;
    HEAP_PTR[NIL_CELL].mark = 0;
    HEAP_PTR[NIL_CELL].payload.par.car = 0;
    HEAP_PTR[NIL_CELL].payload.par.cdr = 0;
}

CellIdx NewCell(void) {
    CellIdx idx;

    if (freelist != FREELIST_NONE) {
        idx = freelist;
        freelist = HEAP_PTR[idx].payload.par.cdr;   /* enlace, en la posicion del cdr */
        celdasLibres--;
        return idx;
    }
    if (nextfree >= MAXCELL) {
        HeapError = 1;
        ErrorFlag = 1;
        return NIL_CELL;
    }
    idx = nextfree;
    nextfree++;
    return idx;
}

CellIdx Cons(CellIdx a, CellIdx b) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TPAIR;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.par.car = a;
    HEAP_PTR[idx].payload.par.cdr = b;
    return idx;
}

CellIdx MakeInt(long v) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TINT;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.int_val = v;
    return idx;
}

#ifndef MYLISP_SIN_FLOTANTES
CellIdx MakeFloat(float v) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TFLOAT;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.float_val = v;
    return idx;
}
#endif

/* TRAT indirecto, igual que el original: la celda guarda UN CellIdx que
 * apunta a un TPAIR con numerador y denominador. Math65 lo aplana; aqui
 * NO, porque eval.c, printer.c y gc.c del Next lo leen con
 * GetCar(idx) -> par interno (ver heap_ops.h). */
CellIdx MakeRat(long n, long d) {
    CellIdx numcell, dencell, inner, idx;

    numcell = MakeInt(n);
    if (HeapError) return NIL_CELL;
    dencell = MakeInt(d);
    if (HeapError) return NIL_CELL;
    inner = Cons(numcell, dencell);
    if (HeapError) return NIL_CELL;

    idx = NewCell();
    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TRAT;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.par.car = inner;
    HEAP_PTR[idx].payload.par.cdr = 0;
    return idx;
}

CellIdx MakeString(const char *s) {
    CellIdx idx;
    static char tmp[MAXSTRLEN + 1];
    unsigned int stridx;

    if (nstrs >= MAXSTR) {
        if (!HeapError) HeapCausa = CAUSA_TABLAS;
        HeapError = 1;
        ErrorFlag = 1;
        return NIL_CELL;
    }
    stridx = nstrs;
    strncpy(tmp, s, MAXSTRLEN);
    tmp[MAXSTRLEN] = '\0';
    StrtabPut(stridx, tmp);
    nstrs++;

    idx = NewCell();
    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TSTRING;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.str_idx = (CellIdx)stridx;
    return idx;
}

CellIdx MakeSym(unsigned int symidx) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TSYM;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.sym_idx = (CellIdx)symidx;
    return idx;
}

CellIdx MakeClosure(CellIdx parametros, CellIdx cuerpo, CellIdx entorno) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    HEAP_PTR[idx].tag = TCLOSURE;
    HEAP_PTR[idx].mark = 0;
    HEAP_PTR[idx].payload.closure.params = parametros;
    HEAP_PTR[idx].payload.closure.cuerpo = cuerpo;
    HEAP_PTR[idx].payload.closure.entorno = entorno;
    return idx;
}

/* En el Next esta funcion era el cuello de botella medido del
 * interprete: hacia un acceso paginado POR CADA comparacion, hasta
 * nsyms accesos completos para reencontrar un simbolo ya conocido
 * (~18s frente a ~2s tras arreglarlo). La solucion de alli fue paginar
 * UNA vez para toda la busqueda; aqui el problema no existe -- no hay
 * paginacion que amortizar, cada comparacion es una lectura de memoria
 * normal a traves de __huge. La busqueda sigue siendo lineal, y sigue
 * siendo el sitio donde mirar si el interprete va lento. */
unsigned int InternSym(const char *name) {
    unsigned int i, j;
    char truncado[SYMLEN + 1];

    strncpy(truncado, name, SYMLEN);
    truncado[SYMLEN] = '\0';

    for (i = 0; i < nsyms; i++) {
        j = 0;
        while (j <= SYMLEN) {
            char c = SYMTAB_PTR[i].nombre[j];
            if (c != truncado[j]) break;
            if (c == '\0') return i;   /* iguales hasta el final */
            j++;
        }
    }
    if (nsyms >= MAXSYM) {
        if (!HeapError) HeapCausa = CAUSA_TABLAS;
        HeapError = 1;
        ErrorFlag = 1;
        return 0;   /* mismo espiritu que el "InternSym := 1" del Pascal */
    }
    j = 0;
    while (truncado[j] != '\0') {
        SYMTAB_PTR[nsyms].nombre[j] = truncado[j];
        j++;
    }
    SYMTAB_PTR[nsyms].nombre[j] = '\0';
    i = nsyms;
    nsyms++;
    return i;
}

/* Los tres sizeof que attic.h da por supuestos al encadenar las zonas.
 * Solo este fichero conoce los structs, asi que la comprobacion tiene
 * que salir de aqui. Ver la cabecera de attic_test.c: TAM_CELDA_ATTIC ya
 * lleva desde la 2.8 un comentario diciendo que el 8 esta CONFIRMADO en
 * Xemu, pero para StrSlot y SymSlot esa comprobacion nunca se hizo. */
unsigned int sizeof_symslot(void) { return (unsigned int)sizeof(SymSlot); }

/* Direccion que la MAQUINA calcula para una ranura, no la que deberia
 * salir. Las usa attic_test.c para comparar contra i*sizeof. Ver
 * decisiones 7.13: cc6502 puede intercambiar los dos bytes bajos del
 * resultado de una multiplicacion de 32 bits. */
unsigned long strtab_dir(unsigned int i) {
    return (unsigned long)(void __huge *)&STRTAB_PTR[i];
}

unsigned long symtab_dir(unsigned int i) {
    return (unsigned long)(void __huge *)&SYMTAB_PTR[i];
}

void heap_tamanos(unsigned int *celda, unsigned int *strslot,
                  unsigned int *symslot) {
    *celda   = (unsigned int)sizeof(Cell);
    *strslot = (unsigned int)sizeof(StrSlot);
    *symslot = (unsigned int)sizeof(SymSlot);
}

unsigned char GetTag(CellIdx idx) {
    return HEAP_PTR[idx].tag;
}

CellIdx GetCar(CellIdx idx) {
    return HEAP_PTR[idx].payload.par.car;
}

CellIdx GetCdr(CellIdx idx) {
    return HEAP_PTR[idx].payload.par.cdr;
}

long GetIntValue(CellIdx idx) {
    return HEAP_PTR[idx].payload.int_val;
}

#ifndef MYLISP_SIN_FLOTANTES
float GetFloatValue(CellIdx idx) {
    return HEAP_PTR[idx].payload.float_val;
}
#endif

unsigned int GetSymIdx(CellIdx idx) {
    return HEAP_PTR[idx].payload.sym_idx;
}

unsigned int GetStrIdx(CellIdx idx) {
    return HEAP_PTR[idx].payload.str_idx;
}

CellIdx GetClosureParams(CellIdx idx) {
    return HEAP_PTR[idx].payload.closure.params;
}

CellIdx GetClosureBody(CellIdx idx) {
    return HEAP_PTR[idx].payload.closure.cuerpo;
}

CellIdx GetClosureEnv(CellIdx idx) {
    return HEAP_PTR[idx].payload.closure.entorno;
}

void SetCar(CellIdx idx, CellIdx nuevoCar) {
    HEAP_PTR[idx].payload.par.car = nuevoCar;
}

/* Ver heap_ops.h: uso interno, nunca expuesta al lenguaje. */
void SetCdr(CellIdx idx, CellIdx nuevoCdr) {
    HEAP_PTR[idx].payload.par.cdr = nuevoCdr;
}

unsigned char GetMark(CellIdx idx) {
    return HEAP_PTR[idx].mark;
}

void SetMark(CellIdx idx, unsigned char valor) {
    HEAP_PTR[idx].mark = valor;
}

CellIdx HeapNextFree(void) {
    return nextfree;
}

/* FASE 1 del GC: poner a 0 la marca de todas las celdas en uso.
 * En el Next esto paginaba por bloques de 1024 celdas para no cambiar
 * de banco una vez por celda. Aqui es un bucle lineal y ya esta -- el
 * direccionamiento plano de __huge se lleva por delante toda esa
 * maquinaria (mismo razonamiento que heap_limpiar_marcas() de Math65). */
void HeapClearMarks(CellIdx tope) {
    CellIdx i;
    for (i = 0; i < tope; i++) {
        HEAP_PTR[i].mark = 0;
    }
}

/* FASE 2 del GC: barrido. Recorre [0, nextfree) y encadena en la lista
 * de libres toda celda SIN marca, exactamente como la consume NewCell()
 * (enlace en la posicion del cdr). */
void HeapSweep(void) {
    CellIdx i;

    freelist = FREELIST_NONE;
    celdasLibres = 0;

    for (i = 0; i < nextfree; i++) {
        if (HEAP_PTR[i].mark == 0) {
            HEAP_PTR[i].tag = TFREE;
            HEAP_PTR[i].payload.par.cdr = freelist;
            freelist = i;
            celdasLibres++;
        }
    }
}

unsigned int HeapDisponibles(void) {
    unsigned int n = (unsigned int)MAXCELL - nextfree;
    n += (unsigned int)celdasLibres;
    return n;
}

long HeapFreeCount(void) {
    return celdasLibres;
}

unsigned char heap_tam_celda(void) {
    return (unsigned char)sizeof(Cell);
}

/* Ver heap_ops.h: viene de gc.c del Next, pero es aritmetica sobre los
 * contadores del heap y nada mas. */
long LiveUsagePercent(void) {
    /* Una operacion por sentencia, con locales. La version de una sola
     * expresion pasaba por la rutina general de multiplicacion de 32 bits
     * de cc6502, que devuelve los bytes bajos intercambiados (decisiones
     * 7.13) -- o sea que el porcentaje que gobierna el GC podia ser falso. */
    long vivas = (long)HeapNextFree();
    long libres = (long)HeapFreeCount();
    long p;

    vivas = vivas - libres;
    p = vivas * 100L;
    p = p / (long)MAXCELL;
    return p;
}

/* =========================================================================
 * 1.5: SAVE / RESTORE (io.c). La disposicion de la celda y las zonas de
 * Attic son privadas de este fichero; io.c solo mueve bytes entre su bufer
 * y el disco. Un solo acceso __huge por sentencia.
 * ========================================================================= */
static void attic_a_ram(unsigned char *buf, const unsigned char __huge *p,
                        unsigned int n) {
    unsigned int i;
    unsigned char c;
    for (i = 0; i < n; i++) {
        c = p[i];
        buf[i] = c;
    }
}

static void ram_a_attic(unsigned char __huge *p, const unsigned char *buf,
                        unsigned int n) {
    unsigned int i;
    unsigned char c;
    for (i = 0; i < n; i++) {
        c = buf[i];
        p[i] = c;
    }
}

/* Copia 'n' celdas desde 'base' a 'buf' (8 bytes cada una) con la marca a 0. */
void HeapSnapCells(CellIdx base, unsigned int n, unsigned char *buf) {
    unsigned int k;

    attic_a_ram(buf, (unsigned char __huge *)&HEAP_PTR[base], n << 3);
    for (k = 0; k < n; k++) {
        ((Cell *)(buf + (k << 3)))->mark = 0;
    }
}

void HeapSnapSyms(unsigned int base, unsigned int n, unsigned char *buf) {
    attic_a_ram(buf, (unsigned char __huge *)&SYMTAB_PTR[base], n << 4);
}

void HeapSnapStrs(unsigned int base, unsigned int n, unsigned char *buf) {
    attic_a_ram(buf, (unsigned char __huge *)&STRTAB_PTR[base], n << 6);
}

/* Deja el heap VACIO con las dimensiones de la imagen: a partir de aqui el
 * estado anterior ya no existe. */
void HeapRestoreBegin(CellIdx ncells, unsigned int nsy, unsigned int nst) {
    freelist = FREELIST_NONE;
    nextfree = ncells;
    celdasLibres = 0;
    nsyms = nsy;
    nstrs = nst;
    ErrorFlag = 0;
    HeapError = 0;
    NIL_CELL = 0;
}

/* Valida y guarda 'n' celdas leidas del disco en 'buf'. Toda referencia
 * tiene que caer dentro de la imagen. Reconstruye la lista de libres: cada
 * TFREE apunta a la anterior y la cabeza es la ultima (igual que HeapSweep).
 * Devuelve 0 si alguna celda no es valida. */
int HeapRestoreCells(CellIdx base, unsigned int n, unsigned char *buf,
                     CellIdx ncells, unsigned int nsy, unsigned int nst) {
    unsigned int k;
    Cell *c;
    CellIdx idx;

    for (k = 0; k < n; k++) {
        c = (Cell *)(buf + (k << 3));
        idx = (CellIdx)(base + k);
        c->mark = 0;
        if ((idx == 0) != (c->tag == TNIL)) return 0;   /* NIL = celda 0 */
        switch (c->tag) {
        case TPAIR:
            if (c->payload.par.car >= ncells || c->payload.par.cdr >= ncells) return 0;
            break;
        case TRAT:
            if (c->payload.par.car >= ncells) return 0;
            break;
        case TSYM:
            if (c->payload.sym_idx >= nsy) return 0;
            break;
        case TSTRING:
            if (c->payload.str_idx >= nst) return 0;
            break;
        case TCLOSURE:
            if (c->payload.closure.params >= ncells ||
                c->payload.closure.cuerpo >= ncells ||
                c->payload.closure.entorno >= ncells) return 0;
            break;
        case TFREE:
            c->payload.par.cdr = freelist;
            freelist = idx;
            celdasLibres++;
            break;
        case TINT: case TFLOAT: case TNIL:
            break;
        default:
            return 0;
        }
    }
    ram_a_attic((unsigned char __huge *)&HEAP_PTR[base], buf, n << 3);
    return 1;
}

/* Guarda 'n' nombres de simbolo (16 B cada uno). */
void HeapRestoreSyms(unsigned int base, unsigned int n, unsigned char *buf) {
    unsigned int k;

    for (k = 0; k < n; k++) {
        buf[(k << 4) + SYMLEN] = 0;
    }
    ram_a_attic((unsigned char __huge *)&SYMTAB_PTR[base], buf, n << 4);
}

void HeapRestoreStrs(unsigned int base, unsigned int n, unsigned char *buf) {
    unsigned int k;

    for (k = 0; k < n; k++) {
        buf[(k << 6) + MAXSTRLEN] = 0;
    }
    ram_a_attic((unsigned char __huge *)&STRTAB_PTR[base], buf, n << 6);
}
