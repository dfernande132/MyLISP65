#include "gc.h"
#include "attic.h"
#include "pila_tareas.h"
#include "eval.h"

/* =========================================================================
 * Ver gc.h. Puerto de src/gc.c de MyLISP_Next.
 * ========================================================================= */

/* ---- Pila de marcado, en Attic RAM. Direccion: attic.h ---- */
#define GCSTACK_PTR ((CellIdx __huge *) ATTIC_GCSTACK)

/* Mapa de remapeo de CompactarStrtab(). Estaba en freeSpace y se movio a
 * Attic RAM al subir MAXSTR a 200 -- ver el comentario de ATTIC_STRMAP en
 * attic.h para el porque y las cuentas. */
#define STRMAP_PTR  ((unsigned char __huge *) ATTIC_STRMAP)

/* COTA DEMOSTRABLE, no una estimacion: cada celda se marca en el
 * MOMENTO DE APILARLA, y solo se apila si no estaba marcada, asi que
 * ninguna celda entra dos veces. Con eso, la pila no puede superar
 * MAXCELL entradas ni en el peor caso imaginable. 32 000 entradas x 2
 * bytes = 64 KB de Attic RAM, de 8 MB. */
#define GCSTACK_MAX MAXCELL

static unsigned long gc_tope = 0;

unsigned int GCProfundidadMaxima = 0;

/* -------------------------------------------------------------------------
 * MarkCell ITERATIVA -- el cambio de fondo de esta etapa
 * ---------------------------------------------------------------------
 * En MyLISP_Next MarkCell era RECURSIVA sobre la estructura de los datos
 * vivos: un TPAIR recursaba en car Y en cdr, o sea un nivel de C por
 * cada ELEMENTO de una lista. Su propio manual lo documenta como el
 * riesgo abierto de la Beta 1 (seccion 11.2): "(clean) funciona desde el
 * REPL pero se cuelga si se dispara desde dentro de un fichero cargado
 * con LOAD", porque ahi la cadena de llamadas es dos niveles mas
 * profunda. Lo taparon quitando el GC de LOAD, no arreglandolo.
 *
 * Y el disparador NO depende de cuanta recursion LISP hubo -- depende de
 * la FORMA DE LOS DATOS VIVOS en el instante del GC. Una lista larga
 * basta. Con el techo de 84 marcos de C medido en este hardware
 * (decisiones 3.10), la version recursiva se colgaria con listas de unas
 * decenas de elementos: exactamente lo que produce cualquier programa
 * del CAS.
 *
 * La version iterativa ya existia: el Next la escribio, la probo y la
 * aparco por costar ~300 bytes que entonces no sobraban (manual 11.2).
 * Aqui se adopta desde el primer dia -- era decision tomada en el plan
 * de trabajo antes de escribir una linea del port.
 *
 * DIFERENCIA con la que escribio el Next: alli la pila de marcado vivia
 * en 4 paginas de 8K, un recurso escaso, asi que la optimizaron para no
 * apilar nada al seguir cadenas de CDR. Aqui la pila esta en Attic RAM y
 * cuesta 64 KB de 8 MB, o sea nada. Se elige la version SIMPLE (apilar
 * todo hijo no marcado) porque es mucho mas facil de verificar y aqui no
 * hay ningun motivo para pagar complejidad por espacio. Es el mismo
 * criterio que ya se aplico al heap y a la pila de tareas.
 * ------------------------------------------------------------------- */

static void empujar(CellIdx c) {
    if (c >= HeapNextFree()) return;   /* fuera del heap entregado */
    if (GetMark(c)) return;            /* ya vista */

    /* Marcar AL APILAR, no al desapilar: es lo que garantiza que ninguna
     * celda entre dos veces, y con ello la cota de GCSTACK_MAX. */
    SetMark(c, 1);

    if (gc_tope >= GCSTACK_MAX) {
        /* Imposible por la cota de arriba. Se comprueba igualmente: un
         * desbordamiento silencioso aqui corromperia Attic RAM ajena, y
         * el coste de la comprobacion es una comparacion. */
        HeapError = 1;
        ErrorFlag = 1;
        return;
    }
    GCSTACK_PTR[gc_tope] = c;
    gc_tope++;
    if (gc_tope > (unsigned long)GCProfundidadMaxima) {
        GCProfundidadMaxima = (unsigned int)gc_tope;
    }
}

static void MarkCell(CellIdx raiz) {
    CellIdx idx, inner;

    empujar(raiz);

    while (gc_tope > 0) {
        gc_tope--;
        idx = GCSTACK_PTR[gc_tope];

        switch (GetTag(idx)) {
            case TPAIR:
                empujar(GetCar(idx));
                empujar(GetCdr(idx));
                break;

            case TRAT:
                /* La celda TRAT guarda UN CellIdx a un TPAIR con
                 * numerador y denominador (heap_ops.h). Apilar el par
                 * interno basta -- sus dos componentes los apilara el
                 * caso TPAIR cuando le toque. Se apilan tambien de forma
                 * explicita, como hacia el original: son llamadas
                 * idempotentes y mantienen el codigo reconocible frente
                 * al del Next. */
                inner = GetCar(idx);
                empujar(inner);
                if (inner < HeapNextFree()) {
                    empujar(GetCar(inner));
                    empujar(GetCdr(inner));
                }
                break;

            case TCLOSURE:
                empujar(GetClosureParams(idx));
                empujar(GetClosureBody(idx));
                empujar(GetClosureEnv(idx));
                break;

            default:
                /* TSYM, TINT, TFLOAT, TNIL, TSTRING, TFREE: sin punteros
                 * que seguir, ya marcada al apilarla */
                break;
        }
    }
}

/* -------------------------------------------------------------------------
 * FASE 4: compactar strtab, igual que hace Pascal con strtab/realtab.
 *
 * En el Next esta funcion era la mas enrevesada del fichero: paginaba
 * por bloques de heap y tenia que SALIRSE a la pagina de tablas cada vez
 * que aparecia un string vivo, para volver a paginar el heap despues.
 * Con acceso __huge todo eso desaparece y queda el algoritmo desnudo:
 * recorrer, remapear, reescribir el indice.
 * ------------------------------------------------------------------- */
static void CompactarStrtab(void) {
    static char buffer[MAXSTRLEN + 1];
    CellIdx tope = HeapNextFree();
    CellIdx i;
    unsigned int stridx, contador;
    unsigned char nuevo;

    /* Se mueve en orden de INDICE, no de celda (F7): tras reciclar celdas
     * los dos ordenes no coinciden y un movimiento en orden de celda pisaba
     * cadenas aun sin mover. Asi cada destino es <= su origen. */
    if (nstrs == 0) return;      /* sin cadenas: no recorrer el monton */

    for (i = 0; i < MAXSTR; i++) STRMAP_PTR[i] = 0xFF;   /* 0xFF = muerta */

    /* 1: apuntar los indices vivos */
    for (i = 0; i < tope; i++) {
        if (GetMark(i) && GetTag(i) == TSTRING) {
            stridx = GetStrIdx(i);
            STRMAP_PTR[stridx] = 0;
        }
    }

    /* 2: bajar los textos vivos, por indice ascendente */
    contador = 0;
    for (stridx = 0; stridx < nstrs; stridx++) {
        nuevo = STRMAP_PTR[stridx];
        if (nuevo != 0xFF) {
            StrtabGet(stridx, buffer);
            StrtabPut(contador, buffer);
            nuevo = (unsigned char)contador;
            STRMAP_PTR[stridx] = nuevo;
            contador++;
        }
    }

    /* 3: reescribir las celdas. Un acceso __huge por sentencia (regla de
     * attic.h). SetCar escribe el campo donde vive el StrIdx (los mismos
     * dos bytes: los accesores son tag-agnosticos, heap_ops.h) */
    for (i = 0; i < tope; i++) {
        if (GetMark(i) && GetTag(i) == TSTRING) {
            stridx = GetStrIdx(i);
            nuevo = STRMAP_PTR[stridx];
            SetCar(i, (CellIdx)nuevo);
        }
    }
    nstrs = contador;
}

/* Contadores del GC (6 sep 2026, decisiones 7.15). Existen porque el
 * recolector es MUDO: no imprime nada ni cuando salta solo ni cuando lo
 * pide (CLEAN). Sin estos dos numeros no habria forma de saber si esta
 * corriendo, y hace falta -- se acaban de arreglar LiveUsagePercent() y
 * el umbral de cadenas, que estaban dando cifras falsas (7.13), asi que
 * conviene poder comprobar que ahora se dispara cuando toca en vez de
 * suponerlo. Los muestra (STATUS). */
unsigned int GCVeces = 0;
long GCUltimaRecuperadas = 0;

/* ---- GC durante la evaluacion (como MyLISP128) ----
 * La reserva cubre lo que un paso del evaluador puede pedir. Si tras
 * recoger queda menos, el umbral baja a la mitad de lo libre, para no
 * recoger en cada paso cuando casi todo esta vivo. */
#define GC_RESERVA_CELDAS  512U
#define GC_RESERVA_CADENAS 8U
#define GC_UMBRAL_MINIMO   16U

static CellIdx gc_vivo = 0;          /* 0 = NIL */
static unsigned int umbral_celdas = GC_RESERVA_CELDAS;
static unsigned int umbral_cadenas = GC_RESERVA_CADENAS;

static void fijar_umbrales(void) {
    unsigned int libre = HeapDisponibles() >> 1;
    unsigned int cad = (unsigned int)(MAXSTR - nstrs) >> 1;
    if (libre > GC_RESERVA_CELDAS) libre = GC_RESERVA_CELDAS;
    if (libre < GC_UMBRAL_MINIMO) libre = GC_UMBRAL_MINIMO;
    if (cad > GC_RESERVA_CADENAS) cad = GC_RESERVA_CADENAS;
    if (cad < 1) cad = 1;
    umbral_celdas = libre;
    umbral_cadenas = cad;
}

void CollectGarbage(CellIdx raizExtra1, CellIdx raizExtra2) {
    CellIdx tope = HeapNextFree();
    long vivasAntes;
    long vivasDespues;

    /* Una operacion por sentencia: aritmetica de 32 bits, ver 7.13. */
    vivasAntes = (long)HeapNextFree();
    vivasDespues = (long)HeapFreeCount();
    vivasAntes = vivasAntes - vivasDespues;

    /* FASE 1: limpiar marcas y marcar lo alcanzable desde las raices.
     * gc_tope se pone a cero aqui y no dentro de MarkCell: todas las
     * llamadas comparten la misma pila, y cada una la deja vacia al
     * terminar su propio recorrido. */
    HeapClearMarks(tope);
    gc_tope = 0;
    GCProfundidadMaxima = 0;
    MarkCell(NIL_CELL);
    MarkCell(raizExtra1);
    MarkCell(raizExtra2);
    MarkCell(gc_vivo);

    /* ---------------------------------------------------------------
     * CUARTA RAIZ: LA PILA DE TAREAS (Etapa 8, decisiones 8.2)
     * ---------------------------------------------------------------
     * Las tres raices de arriba (NIL, T y GlobalEnv) bastan MIENTRAS el
     * GC corra entre expresiones. Se dio por hecho que siempre era asi
     * y NO lo es: (CLEAN) lo teclea el usuario donde quiera, y el GC
     * automatico de LOAD corre con las tareas del propio (LOAD "x")
     * puestas.
     *
     * La pila de tareas guarda, ademas de las expresiones pendientes y
     * los argumentos ya evaluados, los ENTORNOS de las llamadas vivas.
     * Un entorno de llamada es un frame nuevo encadenado a GlobalEnv, y
     * la unica referencia a ese frame es esta pila. Sin marcarla, un
     * (CLEAN) en medio de una evaluacion se lo lleva, la cadena hasta
     * GlobalEnv queda rota, y a partir de ahi CUALQUIER simbolo sale
     * como no ligado -- no se pierde una variable local, se pierde el
     * acceso a todo.
     *
     * MEDIDO en el banco de host antes y despues (CLEANSTRESS.LSP): seis
     * escenarios -- argumentos a medio evaluar, frame de LET, clausulas
     * de COND, EVAL anidado, 60 entornos apilados y una clausura
     * construida en ejecucion -- fallan los seis sin esto y pasan los
     * seis con esto.
     *
     * Se marcan las TRES celdas de cada tarea sin mirar el 'kind': cada
     * tipo usa un subconjunto distinto de c1/c2/c3, y una tabla de que
     * campo vale para cada uno seria trece casos que hay que acordarse
     * de tocar al anadir la tarea catorce. Marcar de mas es gratis
     * (MarkCell ignora lo que no es celda viva y no reentra dos veces);
     * marcar de menos es corrupcion silenciosa.
     * --------------------------------------------------------------- */
    {
        unsigned int nTareas = PilaTareasTope();
        unsigned int i;
        unsigned char kind;
        CellIdx t1, t2, t3;

        for (i = 0; i < nTareas; i++) {
            PilaTareasLeerEn(i, &kind, &t1, &t2, &t3);
            MarkCell(t1);
            MarkCell(t2);
            MarkCell(t3);
        }
    }

    /* FASE 2: barrer el heap principal (heap_ops.c) */
    HeapSweep();

    /* FASE 3 (coma flotante): no aplica -- en MyLISP65 los TFLOAT viven
     * DENTRO de la celda, no en una tabla aparte, asi que no hay nada que
     * compactar (igual que en el Next, y a diferencia del QL) */

    /* FASE 4: compactar strtab */
    CompactarStrtab();

    vivasDespues = (long)HeapNextFree();
    {
        long libres = (long)HeapFreeCount();
        vivasDespues = vivasDespues - libres;
    }
    GCUltimaRecuperadas = vivasAntes - vivasDespues;
    GCVeces++;
    fijar_umbrales();
}

void GCPuntoSeguro(CellIdx vivo, unsigned int necesarias) {
#ifndef GC_ESTRES
    unsigned int libres = HeapDisponibles();
    unsigned int cadenas = (unsigned int)(MAXSTR - nstrs);
    if (libres >= umbral_celdas && libres >= necesarias &&
        cadenas >= umbral_cadenas) return;
#else
    /* Solo para probar en PC: recoger cada GC_ESTRES pasos. */
    static unsigned long pasos;
    (void)necesarias;
    if (++pasos % GC_ESTRES) return;
#endif
    gc_vivo = vivo;
    CollectGarbage(T_CELL, GlobalEnv);
    gc_vivo = 0;
}

int DeberiaDispararseGC(int umbralPorcentaje) {
    /* Igual que LiveUsagePercent(): una operacion por sentencia. Aqui el
     * multiplicador era una VARIABLE, asi que iba por la rutina general
     * seguro. Con 200*80 salia 32830 en vez de 16000, y el umbral quedaba
     * en 328 -- por encima de MAXSTR, o sea que esta condicion NO SE
     * DISPARABA NUNCA. Ver decisiones 7.13. */
    long umbralStrings = (long)MAXSTR;
    long usoCeldas;

    umbralStrings = umbralStrings * (long)umbralPorcentaje;
    umbralStrings = umbralStrings / 100L;

    usoCeldas = LiveUsagePercent();
    if (usoCeldas >= (long)umbralPorcentaje) return 1;
    return ((long)nstrs >= umbralStrings);
}
