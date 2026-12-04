#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "lexer.h"

#define TAILLE_LEX 64
#define MAX_ID 1000

/* Le texte de chaque token suit l'ordre des enum définis dans lexer.h. */
static const char *token_names[] = {
    "program", "var", "integer", "char", "begin", "end", "if", "then", "else",
    "while", "do", "read", "readln", "write", "writeln", "not",
    "id", "nb", "oprel", "opadd", "opmul",
    ";", ".", ",", ":", ":=", "(", ")", "EOF", "commentaire"
};

/* Etat conservé entre deux appels à analyLex. */
static FILE *source_file;
static int current_char;
static int current_line = 1;

/* Valeurs produites par le lexer et lues par le parser. */
int attribut;
char lexeme[TAILLE_LEX];

/* Table des identificateurs construite pendant l'analyse lexicale. */
static char identifier_table[MAX_ID][TAILLE_LEX];
static int identifier_count;

void lexer_init(FILE *fp) {
    source_file = fp;
    current_line = 1;
    identifier_count = 0;
    lexeme[0] = '\0';
}

int get_line(void) {
    return current_line;
}

const char *token_name(int token) {
    return token_names[token];
}

/* Lit un caractère et met à jour le numéro de ligne. */
static int read_char(void) {
    int character = fgetc(source_file);

    if (character == '\n') {
        current_line = current_line + 1;
    }
    return character;
}

/* Remet un caractère dans le fichier après avoir dépassé un lexème. */
static void unread_char(int character) {
    if (character == EOF) {
        return;
    }
    ungetc(character, source_file);
    if (character == '\n') {
        current_line = current_line - 1;
    }
}

/* Ajoute un caractère au lexème courant en normalisant les lettres. */
static void append_to_lexeme(int character) {
    size_t length = strlen(lexeme);

    if (length < TAILLE_LEX - 1) {
        lexeme[length] = (char)tolower(character);
        lexeme[length + 1] = '\0';
    }
}

static void lexical_error(void) {
    if (current_char == EOF) {
        fprintf(stderr, "Erreur lexicale ligne %d : fin de fichier inattendue\n",
                current_line);
    } else {
        fprintf(stderr, "Erreur lexicale ligne %d : caractere inattendu '%c'\n",
                current_line, current_char);
    }
    exit(1);
}

/* Renvoie l'indice d'un identificateur, en l'ajoutant s'il est nouveau. */
int RangerId(void) {
    int i;

    for (i = 0; i < identifier_count; i = i + 1) {
        if (strcmp(identifier_table[i], lexeme) == 0) {
            return i;
        }
    }
    if (identifier_count == MAX_ID) {
        fprintf(stderr, "Table des identificateurs pleine\n");
        exit(1);
    }
    strcpy(identifier_table[identifier_count], lexeme);
    identifier_count = identifier_count + 1;
    return identifier_count - 1;
}

/* Transforme le lexème reconnu en mot clé ou en identificateur. */
int UniLexId(void) {
    int token;

    for (token = T_PROGRAM; token <= T_NOT; token = token + 1) {
        if (strcmp(lexeme, token_names[token]) == 0) {
            return token;
        }
    }
    attribut = RangerId();
    return T_ID;
}

/*
 * Automate lexical du projet.
 * Les états 1 et 3 lisent respectivement les identificateurs et les nombres.
 * Les autres états reconnaissent les opérateurs, séparateurs et commentaires.
 */
int analyLex(void) {
    int state = 0;

    attribut = 0;
    while (1) {
        switch (state) {
        case 0:
            lexeme[0] = '\0';
            current_char = read_char();
            if (current_char == ' ' || current_char == '\t' ||
                current_char == '\n' || current_char == '\r') {
                state = 0;
            } else if (isalpha(current_char)) {
                append_to_lexeme(current_char);
                state = 1;
            } else if (isdigit(current_char)) {
                append_to_lexeme(current_char);
                state = 3;
            } else if (current_char == '=') {
                state = 5;
            } else if (current_char == '<') {
                state = 6;
            } else if (current_char == '>') {
                state = 10;
            } else if (current_char == '+') {
                state = 13;
            } else if (current_char == '-') {
                state = 14;
            } else if (current_char == '|') {
                state = 15;
            } else if (current_char == '&') {
                state = 18;
            } else if (current_char == '*') {
                state = 20;
            } else if (current_char == '/') {
                state = 21;
            } else if (current_char == '%') {
                state = 22;
            } else if (current_char == ':') {
                state = 23;
            } else if (current_char == '(') {
                state = 26;
            } else if (current_char == ')') {
                state = 31;
            } else if (current_char == ';') {
                state = 32;
            } else if (current_char == ',') {
                state = 33;
            } else if (current_char == '.') {
                state = 34;
            } else if (current_char == EOF) {
                state = 35;
            } else {
                state = 17;
            }
            break;

        case 1:
            current_char = read_char();
            if (isalnum(current_char) || current_char == '_') {
                append_to_lexeme(current_char);
            } else {
                state = 2;
            }
            break;
        case 2:
            unread_char(current_char);
            return UniLexId();

        case 3:
            current_char = read_char();
            if (isdigit(current_char)) {
                append_to_lexeme(current_char);
            } else {
                state = 4;
            }
            break;
        case 4:
            unread_char(current_char);
            attribut = atoi(lexeme);
            return T_NB;

        case 5:
            attribut = A_EGL;
            return T_OPREL;
        case 6:
            current_char = read_char();
            if (current_char == '>') {
                state = 8;
            } else if (current_char == '=') {
                state = 9;
            } else {
                state = 7;
            }
            break;
        case 7:
            unread_char(current_char);
            attribut = A_PPQ;
            return T_OPREL;
        case 8:
            attribut = A_DF;
            return T_OPREL;
        case 9:
            attribut = A_PPE;
            return T_OPREL;
        case 10:
            current_char = read_char();
            if (current_char == '=') {
                state = 12;
            } else {
                state = 11;
            }
            break;
        case 11:
            unread_char(current_char);
            attribut = A_PGQ;
            return T_OPREL;
        case 12:
            attribut = A_PGE;
            return T_OPREL;

        case 13:
            attribut = A_ADD;
            return T_OPADD;
        case 14:
            attribut = A_SUB;
            return T_OPADD;
        case 15:
            current_char = read_char();
            if (current_char == '|') {
                state = 16;
            } else {
                state = 17;
            }
            break;
        case 16:
            attribut = A_OR;
            return T_OPADD;
        case 17:
            lexical_error();
            break;
        case 18:
            current_char = read_char();
            if (current_char == '&') {
                state = 19;
            } else {
                state = 17;
            }
            break;
        case 19:
            attribut = A_AND;
            return T_OPMUL;
        case 20:
            attribut = A_MULT;
            return T_OPMUL;
        case 21:
            attribut = A_DIV;
            return T_OPMUL;
        case 22:
            attribut = A_MOD;
            return T_OPMUL;

        case 23:
            current_char = read_char();
            if (current_char == '=') {
                state = 25;
            } else {
                state = 24;
            }
            break;
        case 24:
            unread_char(current_char);
            return T_DP;
        case 25:
            return T_AFF;

        case 26:
            current_char = read_char();
            if (current_char == '*') {
                state = 28;
            } else {
                state = 27;
            }
            break;
        case 27:
            unread_char(current_char);
            return T_PO;
        case 28:
            current_char = read_char();
            if (current_char == '*') {
                state = 29;
            } else if (current_char == EOF) {
                state = 17;
            }
            break;
        case 29:
            current_char = read_char();
            if (current_char == ')') {
                state = 30;
            } else if (current_char == EOF) {
                state = 17;
            } else if (current_char != '*') {
                state = 28;
            }
            break;
        case 30:
            return T_COM;

        case 31:
            return T_PF;
        case 32:
            return T_PV;
        case 33:
            return T_VIR;
        case 34:
            return T_PT;
        case 35:
            return T_EOF;
        }
    }
}

/* Le parser ne reçoit pas les commentaires, qui jouent le rôle de séparateurs. */
int next_token(void) {
    int token;

    do {
        token = analyLex();
    } while (token == T_COM);
    return token;
}
