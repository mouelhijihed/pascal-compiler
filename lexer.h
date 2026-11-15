#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

enum {
    T_PROGRAM, T_VAR, T_INTEGER, T_CHAR, T_BEGIN, T_END, T_IF, T_THEN, T_ELSE,
    T_WHILE, T_DO, T_READ, T_READLN, T_WRITE, T_WRITELN, T_NOT,
    T_ID, T_NB, T_OPREL, T_OPADD, T_OPMUL,
    T_PV, T_PT, T_VIR, T_DP, T_AFF, T_PO, T_PF, T_EOF, T_COM
};

enum {
    A_EGL = 1, A_DF, A_PPQ, A_PPE, A_PGQ, A_PGE,
    A_ADD, A_SUB, A_OR,
    A_MULT, A_DIV, A_MOD, A_AND
};

extern int attribut;
extern char lexeme[];

void lexer_init(FILE *fp);
int analyLex(void);
int next_token(void);
int get_line(void);
const char *token_name(int t);
int UniLexId(void);
int RangerId(void);

#endif
