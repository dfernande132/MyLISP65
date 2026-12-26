#include <string.h>
#include "disco.h"
#include "edit.h"
#include "formato.h"
#include "mensajes.h"
#include "plat.h"
#include "revisa.h"
#include "vista.h"

#define BLOQUE 128
#define buf rv_union                /* prestado: el corrector no lo usa entre revisiones */
#define aviso v_aviso
static char dos[NOMBRE_MAX + 8];        /* "@0:NOMBRE,S,W" */

/* ---- nombres ----------------------------------------------------------- */

/* A mayusculas, como hace LOAD, y con .LSP si no lleva punto. 0 si el DOS no lo
 * admitiria o no cabe en 16 caracteres. */
static unsigned char arregla(char *s) {
    unsigned char n, punto = 0;
    char c;
    for (n = 0; (c = s[n]) != '\0'; n++) {
        if (c >= 'a' && c <= 'z') s[n] = c - 32;
        if (c == '.') punto = 1;
        if (strchr(",:*?\"=@$", c) != 0) return 0;
    }
    if (!punto) {
        if (n > NOMBRE_MAX - 4) return 0;
        strcpy(s + n, ".LSP");
    }
    return n != 0;
}

/* 0 si el DOS esta conforme; si no, el mensaje. Leerlo lo borra: una sola vez
 * por operacion. */
static const char *queja(void) {
    unsigned char n = pl_estado(aviso);
    if (n == 255) return MSG_SIN_UNIDAD;
    return n >= PL_ERROR ? aviso : 0;
}

unsigned char d_existe(const char *nombre, const char **q) {
    if (!pl_abre(PL_LEER, nombre)) *q = MSG_SIN_UNIDAD;
    else {
        *q = queja();
        pl_cierra();
    }
    return *q == 0;
}

/* ---- directorio -------------------------------------------------------- */

static unsigned char leidos, por_leer;

static unsigned char byte(void) {       /* 0 tambien cuando se acaba */
    if (leidos == por_leer) {
        por_leer = pl_lee(buf, BLOQUE);
        leidos = 0;
        if (por_leer == 0) return 0;
    }
    return (unsigned char) buf[leidos++];
}

/* Lee el directorio y deja en 'lista' las entradas .LSP que quepan. El
 * formato es el de un programa BASIC: enlace, numero (bloques) y texto. */
static unsigned int directorio(const char *patron, char *lista, pos_t cabe, unsigned int *libres) {
    unsigned int n = 0, bloques;
    unsigned char c, i;

    *libres = 0;
    leidos = por_leer = 0;
    if (!pl_abre(PL_DIRECTORIO, patron)) return 0;
    byte();
    byte();
    for (;;) {
        c = byte();
        if ((byte() | c) == 0) break;
        bloques = byte();
        bloques |= (unsigned int) byte() << 8;
        while ((c = byte()) == ' ') ;
        if (c != '"') {                 /* la ultima: BLOCKS FREE */
            *libres = bloques;
        } else if (cabe >= V_ENTRADA) {
            for (i = 0; (c = byte()) != 0 && c != '"'; )
                if (i < NOMBRE_MAX) lista[i++] = (char) (c >= 0xc1 && c <= 0xda ? c - 0x80 : c);
            lista[i] = '\0';
            if (i > 4 && strcmp(lista + i - 4, ".LSP") == 0) {
                lista[V_ENTRADA - 2] = (char) bloques;
                lista[V_ENTRADA - 1] = (char) (bloques >> 8);
                lista += V_ENTRADA;
                cabe -= V_ENTRADA;
                n++;
                v_cuenta(n);
            }
        }
        while (c != 0) c = byte();
    }
    pl_cierra();
    return n;
}

/* Elige del directorio; el nombre queda en s ("" si no se elige). */
static const char *elige(char *s) {
    pos_t cabe;
    char *lista = t_hueco(&cabe);
    unsigned int n, libres;
    char pie[40];
    const char *e;
    char *p;

    *s = '\0';
    v_progreso(MSG_LEYENDO, "");
    n = directorio("$", lista, cabe, &libres);
    if ((e = queja()) != 0) return e;
    if (n == 0) return MSG_SIN_LSP;
    strcpy(pie, MSG_ELEGIR);
    p = pie + strlen(pie);
    *v_numero(p, libres) = '\0';
    n = v_elige(lista, n, pie);
    if (n != V_NINGUNA) strcpy(s, lista + n * V_ENTRADA);
    v_repinta();
    return 0;
}

/* ---- cargar ------------------------------------------------------------ */

const char *d_carga(void) {
    char nombre[NOMBRE_MAX + 1];
    const char *e;
    unsigned char n, i, k, mal = 0;
    unsigned int c, total = 0;

    if (ed_cambiado && !v_confirma(MSG_DESCARTAR)) return 0;
    if (!v_pide(MSG_CARGAR, nombre, NOMBRE_MAX)) return 0;
    if (nombre[0] == '\0') {
        e = elige(nombre);
        if (e || nombre[0] == '\0') return e;
    } else if (!arregla(nombre)) {
        return MSG_NOMBRE_MAL;
    }

    v_progreso(MSG_CARGANDO, nombre);
    if (!pl_abre(PL_LEER, nombre)) return MSG_SIN_UNIDAD;
    if ((e = queja()) != 0) {           /* el texto que habia no se toca */
        pl_cierra();
        return e;
    }
    ed_nuevo();
    v_nombre[0] = '\0';
    fm_empezar();
    do {
        n = pl_lee(buf, BLOQUE);
        for (i = k = 0; i < n; i++) {
            c = fm_byte((unsigned char) buf[i]);
            if (c != FM_NADA) buf[k++] = (char) c;
        }
        if (!t_mete(t_largo(), buf, k)) {
            mal = 1;
            break;
        }
        total += n;
        v_cuenta(total);
    } while (n == BLOQUE);
    pl_cierra();
    if (mal) {
        ed_nuevo();
        v_repinta();
        return MSG_NO_CABE;
    }
    mal = queja() != 0;
    ed_cargado();
    /* a medias se queda sin nombre: que no se guarde encima sin querer */
    if (mal) ed_cambiado = 1;
    else strcpy(v_nombre, nombre);
    v_repinta();
    if (mal) return MSG_A_MEDIAS;
    v_progreso(MSG_CARGADO, nombre);
    v_cuenta(total);
    return 0;
}

/* ---- guardar ----------------------------------------------------------- */

const char *d_guarda(unsigned char preguntar) {
    char nombre[NOMBRE_MAX + 1];
    unsigned int libres, bloques;
    unsigned char n, bien;
    const char *e;
    pos_t p, l = t_largo();

    if (l == 0) return MSG_VACIO;           /* LOAD leeria basura */
    strcpy(nombre, v_nombre);
    if (preguntar || nombre[0] == '\0') {
        if (!v_pide(MSG_GUARDAR, nombre, NOMBRE_MAX)) return 0;
        if (nombre[0] == '\0') return 0;
        if (!arregla(nombre)) return MSG_NOMBRE_MAL;
    }

    /* Con @0: el viejo sigue ocupando hasta que se cierra el nuevo: hacen falta
     * bloques libres para todo el texto. El patron no existe a proposito: solo
     * interesa la linea de los bloques libres. */
    v_progreso(MSG_GUARDANDO, nombre);
    directorio("$0:////", buf, 0, &libres);
    if ((e = queja()) != 0) return e;
    bloques = (unsigned int) ((l - 1) / 254) + 1;
    if (bloques > libres) {
        char *q = aviso + strlen(strcpy(aviso, MSG_SIN_SITIO));
        q = v_numero(q, bloques);
        *q++ = '/';
        *v_numero(q, libres) = '\0';
        return aviso;
    }

    strcpy(dos, "@0:");
    strcat(dos, nombre);
    strcat(dos, ",S,W");
    if (strcmp(nombre, v_nombre) != 0) {    /* otro nombre: no pisar sin avisar */
        if (!pl_abre(PL_ESCRIBIR, dos + 1)) return MSG_SIN_UNIDAD;
        n = pl_estado(aviso);
        if (n == 63) {                      /* FILE EXISTS */
            pl_cierra();
            if (!v_confirma(MSG_REEMPLAZAR)) return 0;
            v_progreso(MSG_GUARDANDO, nombre);
            if (!pl_abre(PL_ESCRIBIR, dos)) return MSG_SIN_UNIDAD;
            n = pl_estado(aviso);
        }
    } else {
        if (!pl_abre(PL_ESCRIBIR, dos)) return MSG_SIN_UNIDAD;
        n = pl_estado(aviso);
    }
    if (n >= PL_ERROR) {
        pl_cierra();
        return n == 255 ? MSG_SIN_UNIDAD : aviso;
    }

    bien = 1;
    for (p = 0; p < l && bien; ) {
        for (n = 0; n < BLOQUE && p < l; n++) buf[n] = (char) t_lee(p++);
        bien = pl_escribe(buf, n);
        v_cuenta(p);
    }
    pl_cierra();
    if ((e = queja()) != 0) return e;
    if (!bien) return MSG_ESCRITURA;
    strcpy(v_nombre, nombre);
    ed_cambiado = 0;
    v_barra();
    v_progreso(MSG_GUARDADO, nombre);
    v_cuenta(l);
    return 0;
}
