#include <string.h>
#include "revisa.h"
#include "lisp/lexer.h"
#include "lisp/parser.h"
#include "lisp/entrada_multilinea.h"

unsigned char rv_codigo;
pos_t rv_pos;
unsigned int rv_lin, rv_pista, rv_leidas;
const char *rv_dato;

static pos_t sig;                   /* siguiente linea por leer */
static unsigned int sig_lin;
static unsigned char se_acabo;      /* sig paso del final */
static unsigned char una_sola;

/* De la expresion en curso (los pone el lector). */
static pos_t exp_pos;
static unsigned int exp_lin;
char rv_linea[501], rv_union[501];     /* ver lisp/ram_alta.h */

static unsigned char a_medias;      /* hay lineas acumuladas sin cerrar */
static unsigned char comillas;      /* como en_cadena de entrada_multilinea.c */
static unsigned char hay_comillas;  /* una linea con comillas impares */
static pos_t com_pos;
static unsigned int com_lin;
static unsigned int pista;

static unsigned char fallo;         /* error visto mientras se leia */
static pos_t fallo_pos;
static unsigned int fallo_lin;

/* ---- lectura: los tres avisos que pide LeerExpresionCompleta ----------- */

static void anunciar(int continuando) {
    if (fallo) return;              /* conservar lo de la expresion fallida */
    a_medias = (unsigned char) (continuando != 0);
    if (!continuando) {
        exp_pos = sig;
        exp_lin = sig_lin;
        comillas = 0;
        hay_comillas = 0;
        pista = 0;
    }
}

static void demasiado_larga(void) {
    fallo = RV_EXPR_LARGA;
    fallo_pos = exp_pos;
    fallo_lin = exp_lin;
}

/* Como fichero_leer_linea: hasta max-1 caracteres y el resto se pierde. */
static int leer(char *destino, int max) {
    unsigned int j = 0;
    unsigned char c, comentario = 0, impar = 0;
    pos_t p = sig, ultima = 0;

    if (fallo || se_acabo) return 0;
    if (rv_paso()) {
        fallo = RV_PARADA;
        fallo_pos = exp_pos;
        fallo_lin = exp_lin;
        return 0;
    }
    if (a_medias && pista == 0 && t_lee(p) == '(') pista = sig_lin + 1;
    while ((c = t_lee(p)) != 0 && c != 10) {
        if (j < (unsigned int) max - 1) {
            destino[j++] = (char) c;
        } else if (c != ' ' && c != ';' && !comentario && !fallo) {
            fallo = RV_LINEA_LARGA;
            fallo_pos = p;
            fallo_lin = sig_lin;
        }
        if (!comentario) {
            if (c == '"') {
                comillas ^= 1;
                impar ^= 1;
                ultima = p;
            } else if (c == ';' && !comillas) {
                comentario = 1;
            }
        }
        p++;
    }
    destino[j] = '\0';
    if (impar && !hay_comillas) {
        hay_comillas = 1;
        com_pos = ultima;
        com_lin = sig_lin;
    }
    if (c == 0) {
        se_acabo = 1;
        if (j == 0) return 0;
    } else {
        p++;
    }
    sig = p;
    sig_lin++;
    rv_leidas++;
    if (fallo) return 0;
    return 1;
}

/* ---- de la linea unida al texto ---------------------------------------- */

/* Pone rv_pos y rv_lin en el caracter 'n' (desde 0) de Line. Repite la union:
 * cada linea sin su comentario, separadas por un espacio. */
static void situa(unsigned int n) {
    unsigned char c, q = 0, comentario = 0;
    pos_t p = exp_pos;
    rv_lin = exp_lin;
    while ((c = t_lee(p)) != 0) {
        if (c == 10) {
            if (n == 0) break;
            n--;
            comentario = 0;
            rv_lin++;
        } else if (!comentario) {
            if (c == ';' && !q) {
                comentario = 1;
            } else {
                if (n == 0) break;
                n--;
                if (c == '"') q ^= 1;
            }
        }
        p++;
    }
    rv_pos = p;
}

/* ---- recorrido del parser ---------------------------------------------- */

static unsigned int tok;            /* comienzo del token actual en Line */

static void token(void) {
    tok = Pos;
    while (Line[tok - 1] == ' ') tok++;
    NextToken();
}

static unsigned char da(unsigned char codigo) {
    rv_codigo = codigo;
    rv_dato = "";
    /* con un numero, LastText es el del token anterior */
    if (codigo == RV_LEXICO || (codigo == RV_SOBRA && LastType != TOK_INT
                                && LastType != TOK_RAT && LastType != TOK_FLOAT))
        rv_dato = LastText;
    situa(tok - 1);
    return 1;
}

/* Pila de lo que esta abierto: cada nivel es una lista o un quote. 'nivel' es
 * el contador de profundidad de parser.c. */
static unsigned char pila[PROFUNDIDAD_MAXIMA];
static unsigned char pila_n, nivel;
static unsigned char estado;
enum { LEER, EXPR, ELEMENTO, HECHA };

static unsigned char baja(unsigned char que) {
    if (nivel >= PROFUNDIDAD_MAXIMA) return 0;
    nivel++;
    pila[pila_n++] = que;
    return 1;
}

/* Sigue la expresion hasta el siguiente hallazgo (1) o su final (0). Tras un
 * aviso, 'estado' permite continuar donde iba. */
static unsigned char recorre(void) {
    unsigned char t;
    unsigned int largo;

    for (;;) {
        if (estado == EXPR) {                       /* ParseExpr */
            t = (unsigned char) LastType;
            if (t == TOK_LPAREN) {
                token();
                if (!baja('(')) return estado = LEER, da(RV_PROFUNDA);
                estado = ELEMENTO;
                continue;
            }
            if (t == TOK_QUOTE) {
                token();
                if (!baja('\'')) return estado = LEER, da(RV_PROFUNDA);
                if (LastType == TOK_RPAREN || LastType == TOK_EOF) {
                    estado = HECHA;
                    return da(RV_QUOTE_SOLO);
                }
                continue;
            }
            if (t == TOK_ERROR) {
                estado = LEER;
                return da(strcmp(LastText, "STR?") == 0 ? RV_CADENA : RV_LEXICO);
            }
            estado = HECHA;
            if (t == TOK_RPAREN || t == TOK_EOF) continue;
            largo = Pos - tok;
            if (t == TOK_STRING && largo > MAXSTRLEN + 2) {
                da(RV_CADENA_CORTADA);
                token();
                return 1;
            }
            if (t == TOK_SYMBOL && largo > SYMLEN) {
                da(RV_SIMBOLO_CORTADO);
                token();
                return 1;
            }
            token();
        } else if (estado == HECHA) {               /* acabo una expresion */
            if (pila_n == 0) {
                estado = LEER;
                if (LastType == TOK_EOF) return 0;
                if (LastType == TOK_ERROR && strcmp(LastText, "STR?") == 0)
                    return da(RV_CADENA);
                return da(RV_SOBRA);
            }
            nivel--;
            /* cerrar un quote acaba tambien la expresion que lo contiene */
            if (pila[pila_n - 1] == '\'') pila_n--;
            else estado = ELEMENTO;
        } else {                                    /* ParseList */
            if (LastType == TOK_RPAREN) {
                pila_n--;
                nivel--;        /* el de la lista; el del elemento, en HECHA */
                estado = HECHA;
                token();
                continue;
            }
            if (LastType == TOK_EOF) {
                estado = LEER;
                return da(RV_FALTA_PAR);
            }
            if (nivel >= PROFUNDIDAD_MAXIMA) {
                estado = LEER;
                return da(RV_PROFUNDA);
            }
            nivel++;
            estado = EXPR;
        }
    }
}

/* ---- repaso rapido ----------------------------------------------------- */

/* Copiar, unir y analizar cada expresion cuesta 0,16 s de media a 1 MHz, y casi
 * todas estan bien. rapida() recorre el texto en su sitio y solo da por buena
 * una expresion si es evidente: parentesis cuadrados, menos de 500 caracteres
 * contando comentarios, nombres, cadenas y enteros normales, nada detras.
 * Ante cualquier duda no opina y la juzga el lexer del interprete.
 *
 * Avanza sig y sig_lin hasta donde haya dado por bueno. Devuelve 1 si ha pasado
 * una expresion, 2 si se ha acabado el texto y 0 si duda. */
#define R_ANCHO 499
#define R_HONDO 20          /* 3 niveles del parser por parentesis, como mucho */

static unsigned char letra(unsigned char c) {
    c |= 0x20;
    return c >= 'a' && c <= 'z';
}
/* No escribir (unsigned char) (c - '0') < 10: Calypsi 5.18 lo compara con signo
 * y daria por cifra todo lo que va por debajo del '0'. */
#define CIFRA(c) ((c) >= '0' && (c) <= '9')

/* La cuenta de caracteres va desde el principio de la linea donde empieza la
 * expresion: los blancos de delante tambien los une LOAD. */
static unsigned char tramo_rapido(void) {
    const char *q, *linea, *fin;
    pos_t n;
    unsigned int lineas = 0;
    unsigned char c, k, hondo = 0;

    q = linea = t_tramo(sig, &n);
    fin = q + n;
    while (q != fin) {
        c = (unsigned char) *q++;
        if (c == ' ') continue;
        if (letra(c)) {
            if (hondo == 0) return 0;
            for (k = 1; q != fin; k++) {
                c = (unsigned char) *q;
                if (!letra(c) && !CIFRA(c) && c != '-' && c != '?' && c != '!' && c != '<') break;
                q++;
                if (k == SYMLEN) return 0;
            }
        } else if (c == '(') {
            if (++hondo > R_HONDO) return 0;
        } else if (c == ')') {
            if (hondo == 0) return 0;
            if (--hondo == 0) {             /* detras, solo blancos o comentario */
                while (q != fin && *q == ' ') q++;
                if (q != fin && *q == ';') while (q != fin && *q != 10) q++;
                if (q == fin) {
                    if (sig + (pos_t) (q - linea) != t_largo()) return 0;
                } else if (*q++ != 10) {
                    return 0;
                }
                if (q - linea > R_ANCHO) return 0;
                sig += (pos_t) (q - linea);
                sig_lin += ++lineas;
                rv_leidas += lineas;
                return 1;
            }
        } else if (c == 10 || c == ';') {
            if (c == ';') {
                while (q != fin && *q != 10) q++;
                if (q == fin) break;
                q++;
            }
            lineas++;
            if (hondo == 0) {               /* linea sin nada: hecha */
                sig += (pos_t) (q - linea);
                linea = q;
                sig_lin += lineas;
                rv_leidas += lineas;
                lineas = 0;
            }
        } else if (hondo == 0) {
            return 0;
        } else if (c == '"') {
            for (k = 0; ; k++) {
                if (q == fin || k > MAXSTRLEN) return 0;
                c = (unsigned char) *q++;
                if (c == '"') break;
                if (c == 10) return 0;
            }
        } else if (c == '\'') {
            if (q == fin || (*q != '(' && !letra((unsigned char) *q))) return 0;
        } else if (CIFRA(c)) {
            for (k = 1; q != fin && CIFRA((unsigned char) *q); q++)
                if (++k > 9) return 0;
            if (q == fin || *q == '/' || *q == '.' || (*q | 0x20) == 'e') return 0;
        } else if (c != '-' && c != '+' && c != '*' && c != '=' && c != '/' && c != '<' && c != '>') {
            return 0;
        }
    }
    if (hondo || sig + (pos_t) (q - linea) != t_largo()) return 0;
    sig = t_largo();
    return 2;
}

/* Si ha avanzado antes de dudar, otra vez desde ahi: el trozo podia acabarse a
 * mitad de una expresion que, empezando en ella, cabe entera. */
static unsigned char rapida(void) {
    unsigned char r;
    pos_t antes;
    do {
        antes = sig;
        r = tramo_rapido();
    } while (r == 0 && sig != antes);
    return r;
}

/* ---- */

void rv_empezar(pos_t p, unsigned int lin, unsigned char una) {
    sig = p;
    sig_lin = lin;
    una_sola = una;
    se_acabo = 0;
    fallo = 0;
    rv_leidas = 0;
    estado = LEER;
}

unsigned char rv_siguiente(void) {
    int r;
    unsigned char n;

    rv_pista = 0;
    for (;;) {
        if (estado != LEER && recorre()) return rv_codigo;
        if (una_sola == 2) return rv_codigo = RV_NADA;

        while ((n = rapida()) != 0) {
            if (n == 2 || una_sola) {
                una_sola = 2;               /* no queda nada por mirar */
                return rv_codigo = RV_NADA;
            }
            if (rv_paso()) {
                rv_codigo = RV_PARADA;
                rv_pos = sig;
                rv_lin = sig_lin;
                rv_dato = "";
                return rv_codigo;
            }
        }

        r = LeerExpresionCompleta(leer, 0, anunciar, demasiado_larga);
        rv_dato = "";
        if (r == 0) {
            if (una_sola) una_sola = 2;
            if (fallo) {
                rv_codigo = fallo;
                rv_pos = fallo_pos;
                rv_lin = fallo_lin;
                fallo = 0;
            } else if (a_medias) {
                a_medias = 0;
                rv_codigo = RV_FALTA_PAR;
                rv_pos = exp_pos;
                rv_lin = exp_lin;
            } else {
                return rv_codigo = RV_NADA;
            }
            if (rv_codigo != RV_LINEA_LARGA && rv_codigo != RV_PARADA) {
                rv_pista = pista;
                if (hay_comillas) {     /* lo mas probable: las comillas */
                    rv_codigo = RV_CADENA;
                    rv_pos = com_pos;
                    rv_lin = com_lin;
                    rv_pista = 0;
                }
            }
            return rv_codigo;
        }
        token();
        if (LastType == TOK_EOF) continue;      /* solo espacios */
        if (una_sola) una_sola = 2;
        pila_n = 0;
        nivel = 0;
        estado = EXPR;
    }
}
