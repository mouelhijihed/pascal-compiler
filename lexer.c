#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "lexer.h"

#define TAILLE_LEX 64
#define MAX_ID 1000

const char *noms[] = {
    "program", "var", "integer", "char", "begin", "end", "if", "then", "else",
    "while", "do", "read", "readln", "write", "writeln", "not",
    "id", "nb", "oprel", "opadd", "opmul",
    ";", ".", ",", ":", ":=", "(", ")", "EOF", "commentaire"
};

static FILE *f;
static int car;
static int line = 1;
int attribut;
char lexeme[TAILLE_LEX];
static char tableId[MAX_ID][TAILLE_LEX];
static int nbId = 0;

void lexer_init(FILE *fp) {
    f = fp;
    line = 1;
}

int get_line(void) {
    return line;
}

const char *token_name(int t) {
    return noms[t];
}

static int carSuivant(void) {
    int c = fgetc(f);
    if (c == '\n') {
        line = line + 1;
    }
    return c;
}

static void reculer(int c) {
    if (c == EOF) {
        return;
    }
    ungetc(c, f);
    if (c == '\n') {
        line = line - 1;
    }
}

static void ajouter(int c) {
    size_t len = strlen(lexeme);
    if (len < TAILLE_LEX - 1) {
        lexeme[len] = (char)tolower(c);
        lexeme[len + 1] = '\0';
    }
}

static void erreur(void) {
    if (car == EOF) {
        fprintf(stderr, "Erreur lexicale ligne %d : fin de fichier inattendue\n", line);
    } else {
        fprintf(stderr, "Erreur lexicale ligne %d : caractere inattendu '%c'\n", line, car);
    }
    exit(1);
}

int RangerId(void) {
    int i;
    for (i = 0; i < nbId; i = i + 1) {
        if (strcmp(tableId[i], lexeme) == 0) {
            return i;
        }
    }
    if (nbId == MAX_ID) {
        fprintf(stderr, "Table des identificateurs pleine\n");
        exit(1);
    }
    strcpy(tableId[nbId], lexeme);
    nbId = nbId + 1;
    return nbId - 1;
}

int UniLexId(void) {
    int k;
    for (k = T_PROGRAM; k <= T_NOT; k = k + 1) {
        if (strcmp(lexeme, noms[k]) == 0) {
            return k;
        }
    }
    attribut = RangerId();
    return T_ID;
}

int analyLex(void) {
    int etat = 0;
    attribut = 0;

    while (1) {
        switch (etat) {
        case 0:
            lexeme[0] = '\0';
            car = carSuivant();
            if (car == ' ' || car == '\t' || car == '\n' || car == '\r') etat = 0;
            else if (isalpha(car)) { ajouter(car); etat = 1; }
            else if (isdigit(car)) { ajouter(car); etat = 3; }
            else if (car == '=') etat = 5;
            else if (car == '<') etat = 6;
            else if (car == '>') etat = 10;
            else if (car == '+') etat = 13;
            else if (car == '-') etat = 14;
            else if (car == '|') etat = 15;
            else if (car == '&') etat = 18;
            else if (car == '*') etat = 20;
            else if (car == '/') etat = 21;
            else if (car == '%') etat = 22;
            else if (car == ':') etat = 23;
            else if (car == '(') etat = 26;
            else if (car == ')') etat = 31;
            else if (car == ';') etat = 32;
            else if (car == ',') etat = 33;
            else if (car == '.') etat = 34;
            else if (car == EOF) etat = 35;
            else etat = 17;
            break;
        case 1:
            car = carSuivant();
            if (isalnum(car) || car == '_') ajouter(car);
            else etat = 2;
            break;
        case 2: reculer(car); return UniLexId();
        case 3:
            car = carSuivant();
            if (isdigit(car)) ajouter(car);
            else etat = 4;
            break;
        case 4: reculer(car); attribut = atoi(lexeme); return T_NB;
        case 5: attribut = A_EGL; return T_OPREL;
        case 6:
            car = carSuivant();
            if (car == '>') etat = 8;
            else if (car == '=') etat = 9;
            else etat = 7;
            break;
        case 7: reculer(car); attribut = A_PPQ; return T_OPREL;
        case 8: attribut = A_DF; return T_OPREL;
        case 9: attribut = A_PPE; return T_OPREL;
        case 10:
            car = carSuivant();
            if (car == '=') etat = 12;
            else etat = 11;
            break;
        case 11: reculer(car); attribut = A_PGQ; return T_OPREL;
        case 12: attribut = A_PGE; return T_OPREL;
        case 13: attribut = A_ADD; return T_OPADD;
        case 14: attribut = A_SUB; return T_OPADD;
        case 15:
            car = carSuivant();
            if (car == '|') etat = 16;
            else etat = 17;
            break;
        case 16: attribut = A_OR; return T_OPADD;
        case 17: erreur(); break;
        case 18:
            car = carSuivant();
            if (car == '&') etat = 19;
            else etat = 17;
            break;
        case 19: attribut = A_AND; return T_OPMUL;
        case 20: attribut = A_MULT; return T_OPMUL;
        case 21: attribut = A_DIV; return T_OPMUL;
        case 22: attribut = A_MOD; return T_OPMUL;
        case 23:
            car = carSuivant();
            if (car == '=') etat = 25;
            else etat = 24;
            break;
        case 24: reculer(car); return T_DP;
        case 25: return T_AFF;
        case 26:
            car = carSuivant();
            if (car == '*') etat = 28;
            else etat = 27;
            break;
        case 27: reculer(car); return T_PO;
        case 28:
            car = carSuivant();
            if (car == '*') etat = 29;
            else if (car == EOF) etat = 17;
            break;
        case 29:
            car = carSuivant();
            if (car == ')') etat = 30;
            else if (car == EOF) etat = 17;
            else if (car != '*') etat = 28;
            break;
        case 30: return T_COM;
        case 31: return T_PF;
        case 32: return T_PV;
        case 33: return T_VIR;
        case 34: return T_PT;
        case 35: return T_EOF;
        }
    }
}

int next_token(void) {
    int t;
    do {
        t = analyLex();
    } while (t == T_COM);
    return t;
}
