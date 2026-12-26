#include <string.h>
#include "corrige.h"
#include "edit.h"
#include "mensajes.h"
#include "plat.h"
#include "revisa.h"
#include "vista.h"

/* En el orden de los codigos de revisa.h. */
static const char *const texto[] = {
    MSG_FALTA_PAR, MSG_COMILLAS, MSG_SOBRA, MSG_LEXICO, MSG_PROFUNDA, MSG_EXPR_LARGA,
    MSG_LINEA_LARGA, MSG_PARADO, MSG_CADENA_CORTADA, MSG_SIMBOLO_CORTADO, MSG_QUOTE_SOLO
};

#define m v_aviso
static unsigned int version;        /* texto y cursor del ultimo hallazgo */
static pos_t donde;
static unsigned char a_medias;      /* rv_siguiente() puede continuar */

/* Una vez por linea leida: progreso, y parar con cualquier tecla. */
unsigned char rv_paso(void) {
    if ((rv_leidas & 7) == 0) v_cuenta(rv_leidas);
    if (!pl_hay_tecla()) return 0;
    pl_tecla();
    return 1;
}

static const char *busca(const char *nada) {
    unsigned char n;
    const char *d;

    v_progreso(MSG_REVISANDO, "");
    a_medias = rv_siguiente();
    if (!a_medias) return nada;
    strcpy(m, texto[rv_codigo - 1]);
    if (rv_codigo == RV_PARADA) {
        a_medias = 0;
        return m;
    }
    n = (unsigned char) strlen(m);                  /* los datos largos, cortados */
    for (d = rv_dato; *d && n < sizeof v_aviso - 1; ) m[n++] = *d++;
    m[n] = '\0';
    if (rv_pista) {
        strcat(m, MSG_PISTA);
        *v_numero(m + strlen(m), rv_pista) = '\0';
    }
    ed_va(rv_pos);
    donde = ed_pos;
    version = ed_version;
    return m;
}

const char *c_todo(void) {
    rv_empezar(0, 0, 0);
    return busca(MSG_BIEN);
}

static const char *desde_aqui(unsigned char una, const char *nada) {
    pos_t p = ed_ini_expresion(ed_pos);
    rv_empezar(p, ed_linea_de(p), una);
    return busca(nada);
}

const char *c_siguiente(void) {
    if (a_medias && version == ed_version && donde == ed_pos) return busca(MSG_NO_MAS);
    return desde_aqui(0, MSG_NO_MAS);
}

const char *c_expresion(void) {
    const char *s = desde_aqui(1, MSG_EXPR_BIEN);
    a_medias = 0;                   /* F8 no debe quedarse en ella */
    return s;
}
