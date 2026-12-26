#include <string.h>
#include "lexer.h"
#include "messages.h"

char      Line[MAXLEN + 1];
int       Pos = 1;
TokenType LastType;
char      LastText[MAXSTRLEN + 1];
long      LastInt;
#ifndef MYLISP_SIN_FLOTANTES
float     LastFloat;
#endif
long      LastRatNum;
long      LastRatDen;

/* Len cachea strlen(Line), actualizado solo por SetLine(). Antes,
   CurChar() llamaba a strlen(Line) en cada invocacion (y se invoca
   varias veces por token), y SkipSpaces() volvia a calcularlo por su
   cuenta -- para una linea de hasta 500 caracteres, un NextToken()
   normal podia recalcular strlen(Line) decenas de veces. */
static int Len = 0;

/* Limite de long con signo. 32 bits en z88dk Y en Calypsi
 * (data-representation.rst.txt: long = 32 bits), asi que el valor
 * no cambia en el port -- comprobado, no supuesto. */
#define MAXLONG 2147483647L

void SetLine(const char *texto) {
    strcpy(Line, texto);
    Pos = 1;
    Len = (int)strlen(Line);
}

static char CurChar(void) {
    if (Pos > Len) return ' ';
    return Line[Pos - 1];   /* Line[Pos] en Pascal (1-based) == Line[Pos-1] en C */
}

static int IsDigitC(char c) {
    return (c >= '0') && (c <= '9');
}

static int IsLetterC(char c) {
    return ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'));
}

static void SkipSpaces(void) {
    while (Pos <= Len && Line[Pos - 1] == ' ') Pos++;
    if (Pos <= Len && Line[Pos - 1] == ';') Pos = Len + 1;
}

/* SValInt: convierte [start, end) de Line a long, detectando overflow
   antes de que ocurra (igual que la version Pascal). Devuelve 0 si OK,
   -1 si desbordamiento. Ninguna de las funciones static de este
   fichero se llama a si misma ni forma parte de un ciclo de llamadas
   -- locales static seguros en todas ellas. */
static int SValIntRange(int start, int end, long *result) {
    static int i;
    static int neg;
    static long value;
    static long digit;

    neg = 0;
    value = 0;
    i = start;
    if (i < end && Line[i - 1] == '-') { neg = 1; i++; }

    for (; i < end; i++) {
        digit = Line[i - 1] - '0';
        if (value > (MAXLONG - digit) / 10) {
            return -1;
        }
        value = value * 10 + digit;
    }
    *result = neg ? -value : value;
    return 0;
}

/* Protegido con MYLISP_SIN_FLOTANTES para medir el coste real de la coma
 * flotante: con -DMYLISP_SIN_FLOTANTES esto no llega a existir. */
#ifndef MYLISP_SIN_FLOTANTES
/* Hay exponente en Pos si es E, con signo opcional y al menos una cifra. */
static int HayExponente(void) {
    int i = Pos;

    if (i > Len || (Line[i - 1] != 'E' && Line[i - 1] != 'e')) return 0;
    i++;
    if (i <= Len && (Line[i - 1] == '+' || Line[i - 1] == '-')) i++;
    return i <= Len && IsDigitC(Line[i - 1]);
}

/* SValReal: convierte [start, end) de Line a float: [-]cifras[.cifras][Ee[+-]cifras].
 * Se guardan 9 cifras significativas en un entero y el resto va al exponente.
 * Devuelve -1 si no cabe en un float. */
static int SValRealRange(int start, int end, float *result) {
    static int i, e10, expo;
    static unsigned char neg, negexp, punto;
    static unsigned long m;
    static float r, p;
    static char c;

    neg = negexp = punto = 0;
    m = 0;
    e10 = expo = 0;
    i = start;
    if (i < end && Line[i - 1] == '-') { neg = 1; i++; }

    for (; i < end; i++) {
        c = Line[i - 1];
        if (c == '.') { punto = 1; continue; }
        if (!IsDigitC(c)) break;
        if (m < 100000000UL) {
            m = m * 10 + (unsigned long)(c - '0');
            if (punto) e10--;
        } else if (!punto) {
            e10++;
        }
    }
    if (i < end) {                      /* la E */
        i++;
        if (Line[i - 1] == '+') i++;
        else if (Line[i - 1] == '-') { negexp = 1; i++; }
        for (; i < end; i++) {
            if (expo < 1000) expo = expo * 10 + (Line[i - 1] - '0');
        }
        e10 += negexp ? -expo : expo;
    }

    r = (float)m;
    if (m != 0) {
        for (; e10 > 0; e10--) {
            if (r > 3.402823e37f) return -1;
            r *= 10.0f;
        }
        while (e10 < 0 && r != 0.0f) {
            for (p = 1.0f, i = 0; i < 10 && e10 < 0; i++, e10++) p *= 10.0f;
            r /= p;
        }
    }
    *result = neg ? -r : r;
    return 0;
}

#endif 

void NextToken(void) {
    static int start, fstart;
    static int negative;
    static long numpart, denpart;
    static int errcode;
    static int i, j;

    SkipSpaces();

    if (Pos > Len) {
        LastType = TOK_EOF;
        LastText[0] = '\0';
        return;
    }

    if (CurChar() == '(') {
        LastType = TOK_LPAREN;
        strcpy(LastText, "(");
        Pos++;
        return;
    }

    if (CurChar() == ')') {
        LastType = TOK_RPAREN;
        strcpy(LastText, ")");
        Pos++;
        return;
    }

    if (CurChar() == '\'') {
        LastType = TOK_QUOTE;
        strcpy(LastText, "'");
        Pos++;
        return;
    }

    if (CurChar() == '"') {
        Pos++;
        j = 0;
        LastText[0] = '\0';
        while (Pos <= Len && CurChar() != '"') {
            if (j < MAXSTRLEN) {
                LastText[j++] = CurChar();
            }
            Pos++;
        }
        LastText[j] = '\0';
        if (CurChar() == '"') {
            Pos++;
        } else {
            LastType = TOK_ERROR;
            strcpy(LastText, "STR?");
            return;
        }
        /* los strings NO se normalizan a mayusculas */
        LastType = TOK_STRING;
        return;
    }

    if (IsLetterC(CurChar())) {
        start = Pos;
        while (Pos <= Len &&
               (IsLetterC(CurChar()) || IsDigitC(CurChar()) ||
                CurChar() == '-' || CurChar() == '?' ||
                CurChar() == '!' || CurChar() == '<')) {
            Pos++;
        }
        j = 0;
        for (i = start; i < Pos && j < SYMLEN; i++) {
            char c = Line[i - 1];
            if (c >= 'a' && c <= 'z') c = (char)(c - 32);
            LastText[j++] = c;
        }
        LastText[j] = '\0';
        LastType = TOK_SYMBOL;
        return;
    }

    if (CurChar() == '+' || CurChar() == '*' || CurChar() == '=') {
        LastType = TOK_SYMBOL;
        LastText[0] = CurChar();
        LastText[1] = '\0';
        Pos++;
        return;
    }

    if (CurChar() == '<' || CurChar() == '>') {
        LastText[0] = CurChar();
        LastText[1] = '\0';
        Pos++;
        if (Pos <= Len && Line[Pos - 1] == '=') {
            LastText[1] = '=';
            LastText[2] = '\0';
            Pos++;
        }
        LastType = TOK_SYMBOL;
        return;
    }

    if (CurChar() == '/') {
        LastType = TOK_SYMBOL;
        strcpy(LastText, "/");
        Pos++;
        return;
    }

    negative = 0;
    if (CurChar() == '-') {
        if (Pos + 1 <= Len && IsDigitC(Line[Pos])) {
            negative = 1;
            Pos++;
        } else {
            LastType = TOK_SYMBOL;
            strcpy(LastText, "-");
            Pos++;
            return;
        }
    }

    if (IsDigitC(CurChar())) {
        start = Pos;
        fstart = negative ? Pos - 1 : Pos;
        while (Pos <= Len && IsDigitC(CurChar())) Pos++;

#ifndef MYLISP_SIN_FLOTANTES
        if (Pos <= Len && (CurChar() == '.' || HayExponente())) {
            if (CurChar() == '.') {
                if (Pos + 1 > Len || !IsDigitC(Line[Pos])) {
                    LastType = TOK_ERROR;
                    strcpy(LastText, "FLT?");
                    return;
                }
                Pos++;
                while (Pos <= Len && IsDigitC(CurChar())) Pos++;
            }
            if (HayExponente()) {
                Pos += 2;       /* E y el signo o la primera cifra */
                while (Pos <= Len && IsDigitC(CurChar())) Pos++;
            }
            if (SValRealRange(fstart, Pos, &LastFloat) == -1) {
                LastType = TOK_ERROR;
                strcpy(LastText, MSG_LEX_DESBORDAMIENTO);
                return;
            }
            LastType = TOK_FLOAT;
            return;
        }

#endif
        errcode = SValIntRange(start, Pos, &numpart);
        if (errcode == -1) {
            LastType = TOK_ERROR;
            strcpy(LastText, MSG_LEX_DESBORDAMIENTO);
            return;
        }
        if (negative) numpart = -numpart;

        if (Pos <= Len && CurChar() == '/') {
            Pos++;
            if (!IsDigitC(CurChar())) {
                LastType = TOK_ERROR;
                strcpy(LastText, "RAT?");
                return;
            }
            start = Pos;
            while (Pos <= Len && IsDigitC(CurChar())) Pos++;
            errcode = SValIntRange(start, Pos, &denpart);
            if (errcode == -1) {
                LastType = TOK_ERROR;
                strcpy(LastText, MSG_LEX_DESBORDAMIENTO);
                return;
            }
            if (denpart == 0) {
                LastType = TOK_ERROR;
                strcpy(LastText, "zero denominator");
                return;
            }
            LastType   = TOK_RAT;
            LastRatNum = numpart;
            LastRatDen = denpart;
            return;
#ifdef MYLISP_SIN_FLOTANTES
        } else if (Pos <= Len && CurChar() == '.') {
            LastType = TOK_ERROR;
            strcpy(LastText, "FLT-OFF");
            return;
#endif
        } else {
            LastType = TOK_INT;
            LastInt  = numpart;
            return;
        }
    }

    LastType = TOK_ERROR;
    LastText[0] = CurChar();
    LastText[1] = '\0';
    Pos++;
}
