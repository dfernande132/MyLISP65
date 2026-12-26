/* COPIA del interprete: no editar aqui (tools/traer_lisp.py). */
#include <string.h>
#include "lexer.h"
#include "messages.h"

#ifndef BUFFERS_ALTOS
char      Line[MAXLEN + 1];
#endif
int       Pos = 1;
TokenType LastType;
char      LastText[MAXSTRLEN + 1];
long      LastInt;
float     LastFloat;
long      LastRatNum;
long      LastRatDen;

/* Len cachea strlen(Line), actualizado solo por SetLine(). Antes,
   CurChar() llamaba a strlen(Line) en cada invocacion (y se invoca
   varias veces por token), y SkipSpaces() volvia a calcularlo por su
   cuenta -- para una linea de hasta 500 caracteres, un NextToken()
   normal podia recalcular strlen(Line) decenas de veces. */
static int Len = 0;

/* Limite de long con signo (long = 32 bits en Calypsi, segun su
 * documentacion de representacion de datos). */
#define MAXLONG 2147483647L

void SetLine(const char *texto) {
    strcpy(Line, texto);
    Pos = 1;
    Len = (int)strlen(Line);
}

static char CurChar(void) {
    if (Pos > Len) return ' ';
    return Line[Pos - 1];   /* Pos es 1-based */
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
   antes de que ocurra. Devuelve 0 si OK,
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
#define SValRealRange(a, b, c) RealNoCabe(a, b)   /* MyEDIT: ver traer_lisp.py */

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
