#ifndef HEAP_OPS_H
#define HEAP_OPS_H

/* =========================================================================
 * MyLISP65 - Heap de celdas en Attic RAM (Etapa 1)
 * =========================================================================
 * Puerto de src/heap_ops.h de MyLISP_Next. La API publica es LA MISMA,
 * nombre por nombre, a proposito: eval.c, eval_iterativo.c, gc.c,
 * printer.c y parser.c del Next llaman a estas funciones y se portan sin
 * tocar ninguna llamada.
 *
 * TRES diferencias con el original, todas de mecanismo, ninguna de
 * modelo de datos:
 *
 *   1. Desaparece heap_paged.h/c. En el Next, cada acceso a una celda
 *      era DI + cambio de MMU2 + memcpy de 8 bytes a un buffer +
 *      desempaquetado con get16/get32 + restaurar pagina + EI. Eso no
 *      era una eleccion de diseno: era obligatorio, porque entre el
 *      codigo y la celda habia un cambio de banco. En el MEGA65, un
 *      puntero __huge da direccionamiento plano de 32 bits y el
 *      compilador genera el codigo el solo (decisiones.md de Math65,
 *      3.15, verificado en Xemu en la 3.17). Aqui la celda se lee y se
 *      escribe DIRECTAMENTE, campo a campo.
 *      Decision de Dani (5 sep 2026): acceso directo desde el principio,
 *      replicando el mecanismo de hito2/heap.c de Math65.
 *
 *   2. Se van los __z88dk_fastcall (convencion de llamada de z88dk).
 *
 *   3. sizeof(float) es 4 en Calypsi (IEEE-754 de 32 bits) y era 6 en
 *      z88dk. El campo cabe igual en el payload de 6 bytes.
 *
 * Lo que NO cambia, y son decisiones del LENGUAJE MyLISP que se
 * replican tal cual aunque Math65 haga otra cosa:
 *
 *   - Los tags y sus valores (TPAIR=0 ... TSTRING=8).
 *   - NIL_CELL es la celda 0, una celda REAL creada en heap_ops_init().
 *     Math65 reserva el indice 0 como "no hay celda"; aqui el 0 es NIL
 *     de verdad y el centinela de la lista de libres es 0xFFFF.
 *   - TRAT guarda UN CellIdx que apunta a un TPAIR con numerador y
 *     denominador. Math65 aplana eso en dos CellIdx dentro de la propia
 *     celda; aqui NO se aplana, porque eval.c, printer.c y gc.c del Next
 *     leen el racional con GetCar(idx) -> par interno, y aplanarlo
 *     obligaria a tocar los tres.
 *   - Los simbolos se internan por NOMBRE (InternSym devuelve un indice
 *     de symtab), no por celda: dos TSYM del mismo nombre pueden ser dos
 *     celdas distintas con el mismo sym_idx, y la igualdad de simbolos
 *     compara sym_idx. Math65 interna a nivel de celda. Cambiarlo aqui
 *     rompería la comparacion de simbolos de eval.c.
 *   - La tabla de strings NO tiene pila de libres: el GC la compacta
 *     (CompactarStrtab, Etapa 5). Math65 si reutiliza huecos.
 *   - Los accesores son TAG-AGNOSTICOS: GetCar() sobre un TRAT devuelve
 *     su par interno, GetSymIdx() y GetCar() leen los mismos dos bytes.
 *     Eso funciona porque todos los miembros de 16 bits de la union
 *     empiezan en el mismo sitio, igual que en el original leian
 *     bytes[1..2] sin mirar el tag.
 * ========================================================================= */

/* --- tags de celda (constantes en vez de enum, para controlar el byte
   almacenado con precision -- mismo orden que TagType en MYLISP.pas) --- */
#define TPAIR    0
#define TSYM     1
#define TINT     2
#define TRAT     3
#define TFLOAT   4
#define TNIL     5
#define TFREE    6
#define TCLOSURE 7
#define TSTRING  8

typedef unsigned int CellIdx;   /* 16 bits en Calypsi, igual que en z88dk */

/* MAXCELL vivia en heap_paged.h, que ya no existe. 32000 celdas x 8
 * bytes = 256 000 B en Attic RAM (de 8 MB) -- decision de Dani: el
 * MISMO numero que el Next, para que cualquier divergencia de
 * comportamiento con CAS.LSP sea un bug de port y no una diferencia de
 * configuracion. El techo real no es la RAM sino el rango de CellIdx
 * (16 bits, y 0xFFFF reservado como centinela de la lista de libres).
 *
 * ETAPA 8 (6 sep 2026): 32000 -> 32768, los "32k celdas" literales que
 * el usuario pidio al empezar el port. Ya no se busca la paridad con el
 * Next: CAS.LSP carga y funciona, asi que esa red de seguridad ya no
 * hace falta. Verificado ANTES de subirlo, no despues:
 *
 *   - CellIdx es 'unsigned int' (16 bits SIN signo): 32768 esta dentro
 *     de rango con muchisimo margen, y no hay ni un bucle de celdas con
 *     'int' con signo, donde 32768 habria sido un desbordamiento
 *     silencioso. HeapSweep y CompactarStrtab usan CellIdx.
 *   - El centinela de la lista de libres es 0xFFFF, que sigue muy por
 *     encima del mayor indice valido (32767).
 *   - Cuesta 6144 B mas de heap, y arrastra GCSTACK (x2) y EQSTACK (x4)
 *     porque los dos estan acotados por MAXCELL. attic.h los recoloca
 *     solo: son constantes de compilacion, no aritmetica de ejecucion.
 *
 * Y lo que NO cambia: los TAMANOS de ranura siguen siendo los mismos
 * (8, 64, 16, 8, 2, 4, 1). Lo que se toca aqui son CUANTAS ranuras hay,
 * no como de grandes son, asi que esto no reabre el fallo de la 7.13. */
#define MAXCELL   32768
#define TAM_CELDA 8

/* -------------------------------------------------------------------------
 * LIMITES DE LAS TABLAS (subidos el 6 sep 2026, decisiones 7.12)
 * -------------------------------------------------------------------------
 * Los valores de partida eran los de MYLISP.pas, de la epoca del QL:
 * MAXSYM 200, SYMLEN 8, MAXSTR 50, MAXSTRLEN 36. El de simbolos se agoto
 * de verdad y MEDIDO: interprete (49 simbolos internados al arrancar) +
 * REGRESS.LSP + CAS.LSP + PCAS.LSP = 201 simbolos distintos, uno por
 * encima del techo. Con los NUEVE ejemplos del disco harian falta 264.
 *
 * MAXSYM se agota de forma ACUMULATIVA en toda la sesion, no por
 * fichero: el GC compacta la tabla de textos (CompactarStrtab) pero NO
 * toca 'nsyms'. Es correcto -- un simbolo internado puede estar
 * referenciado desde cualquier sitio -- pero significa que cargar tres
 * ficheros seguidos suma sus simbolos.
 *
 * DONDE ESTA EL COSTE, que no es donde parece: estas cuatro tablas viven
 * en Attic RAM, donde sobran megas. Lo que MAXSYM cuesta es TIEMPO --
 * InternSym() hace busqueda LINEAL y se llama por cada simbolo de cada
 * linea parseada (ver su comentario en heap_ops.c). Por eso 400 y no
 * 1000: cubre los nueve ejemplos con un 50% de margen y duplica el peor
 * caso de busqueda en vez de quintuplicarlo.
 *
 * ETAPA 8: 400 -> 512. El coste en tiempo NO sube: InternSym recorre
 * 'nsyms' (los que hay de verdad, 114 tras cargar REGRESS+CAS+PCAS), no
 * MAXSYM. Subir el techo no alarga ni una busqueda; solo permite que
 * nsyms crezca mas antes de agotarse. En Attic son 1792 B mas.
 *
 * SYMLEN 8 -> 16 elimina colisiones REALES ya medidas: con 8,
 * 'NUMBERP-n' y 'NUMBERP-s' de REGRESS.LSP son el MISMO simbolo (igual
 * que 'SYMBOLP-n'/'SYMBOLP-s' y 'EQUAL-STR'/'EQUAL-STR2'). Hoy es
 * inofensivo porque son nombres de test entrecomillados y no funciones,
 * pero con codigo de usuario dos funciones que compartieran 8 caracteres
 * se pisarian en silencio.
 *
 * MAXSTRLEN 36 -> 60 porque test.lsp tiene una cadena de 49 caracteres
 * que hoy se trunca sin avisar.
 *
 * ESTE ES EL UNICO SITIO donde se definen. Antes SYMLEN estaba tambien
 * en lexer.h, y MAXSTRLEN estaba ahi con OTRO NOMBRE (STRLEN 36) --
 * subir uno sin el otro habria hecho que el lexer truncara a 36 mientras
 * el heap admitia 60, en silencio. lexer.h incluye ahora esta cabecera.
 * ------------------------------------------------------------------- */
#define MAXSYM 512

/* -------------------------------------------------------------------------
 * TODAS LAS RANURAS DE ATTIC RAM SON POTENCIA DE DOS. NO ES ESTETICA.
 * -------------------------------------------------------------------------
 * MEDIDO en Xemu (decisiones 7.13): con ciertos tamanos de ranura, la
 * direccion sale con LOS DOS BYTES BAJOS INTERCAMBIADOS. La CAUSA sigue
 * sin establecer -- ver la 7.17: la explicacion que dio la 7.13 ("la
 * rutina general de multiplicacion esta rota") fue refutada por Math65.
 * Lo que aqui manda es la tabla, que esta medida y no depende de por que:
 *
 *     BIEN:  1, 2, 4, 8, 16, 17, 32, 64
 *     MAL:   7, 37, 61
 *
 * Los que van bien son los que el compilador resuelve con desplazamientos
 * en linea (las potencias de dos, y el 17 = 16+1). Los que van mal son los
 * que le obligan a llamar a la rutina general.
 *
 * Con ranura de 61 el indice 5 daba 12545 en vez de 305 (0x0131 -> 0x3101),
 * lo que aterrizaba en symtab+345 = ranura 20 de simbolos, byte 5, y pisaba
 * el terminador de "EQUAL". De ahi el "ERR: unbound: EQUAL" que costo una
 * tarde entera.
 *
 * SYMLEN se deja en 15 (ranura 16) aunque el 17 este MEDIDO como correcto:
 * la regla "toda ranura es potencia de dos" se comprueba de un vistazo y
 * sobrevive a cambios futuros; "17 tambien vale" hay que recordarlo.
 * ------------------------------------------------------------------- */
#define SYMLEN 15
/* ETAPA 8: 200 -> 255. Es EL TECHO, no un numero elegido: CompactarStrtab
 * (gc.c) guarda el indice remapeado en un 'unsigned char nuevo' y usa
 * 0xFF = 255 como centinela de "aun sin remapear". Con MAXSTR 255 los
 * indices validos son 0..254 y el centinela queda libre; con 256 el
 * indice 255 seria indistinguible del centinela y el GC perderia
 * cadenas EN SILENCIO. Subir de aqui exige cambiar ese tipo a
 * 'unsigned int' y doblar la zona STRMAP. */
#define MAXSTR 255
/* 63+1 = 64 y 15+1 = 16: ranuras potencia de dos, ver arriba. */
#define MAXSTRLEN 63

/* symtab y strtab viven en Attic RAM, justo detras del array de celdas
 * -- mismo mecanismo __huge, misma idea que la PAGINA_TABLAS del Next
 * (Tecnica L1 de Level9): no ocupan ni un byte de la ventana de 32K.
 * Se accede por indice, nunca por puntero directo. */
/* Tamanos REALES de los structs segun cc6502 -- attic.h los da por
 * supuestos (TAM_CELDA_ATTIC, TAM_STRSLOT_ATTIC, TAM_SYMSLOT_ATTIC) y
 * si no coinciden, las zonas de Attic RAM se solapan. */
unsigned int sizeof_symslot(void);   /* diagnostico temporal, 7.13 */
unsigned long strtab_dir(unsigned int i);
unsigned long symtab_dir(unsigned int i);

void heap_tamanos(unsigned int *celda, unsigned int *strslot,
                  unsigned int *symslot);

void SymtabGet(unsigned int i, char destino[SYMLEN + 1]);
void StrtabGet(unsigned int i, char destino[MAXSTRLEN + 1]);
void StrtabPut(unsigned int i, const char origen[MAXSTRLEN + 1]);

extern unsigned int nsyms;
extern unsigned int nstrs;

extern CellIdx NIL_CELL;
extern int ErrorFlag;
extern int HeapError;
extern unsigned char HeapCausa;   /* que se agoto primero; 0 = celdas */
#define CAUSA_CELDAS 0
#define CAUSA_TABLAS 1
#define CAUSA_PILA   2

void heap_ops_init(void);

/* --- gestion basica --- */
CellIdx NewCell(void);

/* --- constructores --- */
CellIdx Cons(CellIdx a, CellIdx b);
CellIdx MakeInt(long v);
#ifndef MYLISP_SIN_FLOTANTES
CellIdx MakeFloat(float v);
#endif
CellIdx MakeRat(long n, long d);
CellIdx MakeString(const char *s);
CellIdx MakeSym(unsigned int symidx);
CellIdx MakeClosure(CellIdx parametros, CellIdx cuerpo, CellIdx entorno);

/* --- tabla de simbolos --- */
unsigned int InternSym(const char *name);

/* --- accesores de lectura ---
 * En el Next llevaban __z88dk_fastcall porque cada una hacia un acceso
 * paginado completo y eran las funciones mas llamadas del interprete.
 * Aqui son una lectura de memoria a traves de un puntero __huge; la
 * convencion de llamada de Calypsi ya pasa los argumentos por
 * pseudo-registros de zero page (decisiones.md 1.4.1), no hay nada
 * equivalente que pedir. */
unsigned char GetTag(CellIdx idx);
CellIdx       GetCar(CellIdx idx);
CellIdx       GetCdr(CellIdx idx);
long          GetIntValue(CellIdx idx);
#ifndef MYLISP_SIN_FLOTANTES
float         GetFloatValue(CellIdx idx);
#endif
unsigned int  GetSymIdx(CellIdx idx);
unsigned int  GetStrIdx(CellIdx idx);
CellIdx       GetClosureParams(CellIdx idx);
CellIdx       GetClosureBody(CellIdx idx);
CellIdx       GetClosureEnv(CellIdx idx);

/* Mutacion de bajo nivel -- solo para uso interno del entorno global
 * (replica el "carf[GlobalEnv] := ..." de MYLISP.pas). NUNCA se expone
 * al lenguaje Lisp; MyLISP sigue siendo deliberadamente inmutable. */
void SetCar(CellIdx idx, CellIdx nuevoCar);

/* SetCdr: NO existe en MyLISP_Next. Se anade con la MISMA restriccion
 * que SetCar -- uso interno, nunca expuesta al lenguaje: MyLISP sigue
 * sin RPLACD ni forma alguna de mutar una lista ya construida.
 *
 * Hace falta para construir listas de forma ITERATIVA: para anadir por
 * el final hay que poder tocar el cdr del ultimo par. La alternativa
 * (construir del reves y luego invertir) gasta el doble de celdas y
 * deja la mitad como basura. La usa AppendLists(); ver eval.c. */
void SetCdr(CellIdx idx, CellIdx nuevoCdr);

/* --- soporte del GC mark-sweep (Etapa 5) ---
 * El byte de marca vive DENTRO de la celda, no en un array aparte. */
unsigned char GetMark(CellIdx idx);
void SetMark(CellIdx idx, unsigned char valor);

CellIdx HeapNextFree(void);
void HeapSweep(void);
void HeapClearMarks(CellIdx tope);

/* Contador de celdas libres en TIEMPO REAL (O(1) para leerlo). En el
 * Next se descubrio empiricamente que recorrer la freelist en cada
 * consulta era inaceptable: DeberiaDispararseGC() se llama a menudo. */
long HeapFreeCount(void);

/* Celdas disponibles: las nunca entregadas mas las recicladas. */
unsigned int HeapDisponibles(void);

/* Porcentaje de celdas VIVAS (entregadas menos las que estan en la
 * lista de libres). En MyLISP_Next vivia en gc.c, pero es aritmetica
 * pura sobre dos contadores del heap -- ni marca ni barre. Se mueve
 * aqui para que (STATUS) no dependa del modulo de GC, que en la Etapa
 * 3a todavia no existe. gc.c NO la redefine cuando llegue (Etapa 5):
 * la usa desde aqui, igual que DeberiaDispararseGC(). */
long LiveUsagePercent(void);

/* Diagnostico: sizeof(Cell) tal y como lo ve el compilador. El diseño
 * asume 8 exactos; Calypsi no alinea ni mete padding por defecto
 * (decisiones.md de Math65, 1.4.2), pero se comprueba en vez de
 * asumirlo -- mismo criterio que uso Math65 en su 3.17. */
unsigned char heap_tam_celda(void);

/* 1.5: SAVE / RESTORE */
void HeapSnapCells(CellIdx base, unsigned int n, unsigned char *buf);
void HeapSnapSyms(unsigned int base, unsigned int n, unsigned char *buf);
void HeapSnapStrs(unsigned int base, unsigned int n, unsigned char *buf);
void HeapRestoreBegin(CellIdx ncells, unsigned int nsy, unsigned int nst);
int  HeapRestoreCells(CellIdx base, unsigned int n, unsigned char *buf,
                      CellIdx ncells, unsigned int nsy, unsigned int nst);
void HeapRestoreSyms(unsigned int base, unsigned int n, unsigned char *buf);
void HeapRestoreStrs(unsigned int base, unsigned int n, unsigned char *buf);

#endif
