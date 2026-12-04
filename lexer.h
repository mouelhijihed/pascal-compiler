#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

/* Codes des unités lexicales renvoyées au parser. */
enum {
    T_PROGRAM, T_VAR, T_INTEGER, T_CHAR, T_BEGIN, T_END, T_IF, T_THEN, T_ELSE,
    T_WHILE, T_DO, T_READ, T_READLN, T_WRITE, T_WRITELN, T_NOT,
    T_ID, T_NB, T_OPREL, T_OPADD, T_OPMUL,
    T_PV, T_PT, T_VIR, T_DP, T_AFF, T_PO, T_PF, T_EOF, T_COM
};

/* Attributs associés aux opérateurs ou aux nombres. */
enum {
    A_EGL = 1, A_DF, A_PPQ, A_PPE, A_PGQ, A_PGE,
    A_ADD, A_SUB, A_OR,
    A_MULT, A_DIV, A_MOD, A_AND
};

extern int attribut;
extern char lexeme[];

/* Prépare l'analyse d'un nouveau fichier source. */
void lexer_init(FILE *fp);

/* Lit une unité lexicale; next_token ignore aussi les commentaires. */
int analyLex(void);
int next_token(void);

/* Informations utilisées par les messages d'erreur et le parser. */
int get_line(void);
const char *token_name(int t);

/* Gestion de la table des identificateurs. */
int UniLexId(void);
int RangerId(void);

#endif
