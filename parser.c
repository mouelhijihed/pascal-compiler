#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "lexer.h"
#include "parser.h"

#define MAX_SYMBOLS 256
#define MAX_DECLARATION_IDS 256
#define MAX_INTERMEDIATE_LINES 4096
#define INTERMEDIATE_LINE_LENGTH 160
#define MAX_IDENTIFIER_LENGTH 64

typedef enum {
    TYPE_INTEGER,
    TYPE_CHAR
} Type;

typedef struct {
    char name[MAX_IDENTIFIER_LENGTH];
    Type type;
} Symbol;

/*
 * Le parser réalise trois tâches en une seule descente :
 * 1. reconnaître la grammaire;
 * 2. vérifier les identificateurs et les types;
 * 3. produire le code intermédiaire à pile.
 */
static int tok;
static Symbol symbol_table[MAX_SYMBOLS];
static int symbol_count;
static char intermediate_code[MAX_INTERMEDIATE_LINES][INTERMEDIATE_LINE_LENGTH];
static int intermediate_line_count;
static int next_label;

static void syntax_error(const char *expected) {
    fprintf(stderr, "Erreur syntaxique ligne %d : attendu %s, trouve '%s'\n",
            get_line(), expected, token_name(tok));
    exit(1);
}

static void semantic_error(const char *message) {
    fprintf(stderr, "Erreur semantique ligne %d : %s\n", get_line(), message);
    exit(1);
}

static void semantic_error_identifier(const char *message, const char *name) {
    fprintf(stderr, "Erreur semantique ligne %d : %s '%s'\n",
            get_line(), message, name);
    exit(1);
}

/* Avance d'un token; lexeme et attribut sont alors mis à jour par le lexer. */
static void advance_token(void) {
    tok = next_token();
}

/* Vérifie le token courant puis passe au suivant. */
static void consume(int expected) {
    if (tok != expected) {
        syntax_error(token_name(expected));
    }
    advance_token();
}

/* Ajoute une instruction au tableau de code; elle sera affichée à la fin. */
static void emit(const char *format, ...) {
    va_list args;

    if (intermediate_line_count == MAX_INTERMEDIATE_LINES) {
        fprintf(stderr, "Erreur : code intermediaire trop volumineux\n");
        exit(1);
    }
    va_start(args, format);
    vsnprintf(intermediate_code[intermediate_line_count],
              INTERMEDIATE_LINE_LENGTH, format, args);
    va_end(args);
    intermediate_line_count = intermediate_line_count + 1;
}

/* Fournit un numéro unique pour les labels de if et de while. */
static int new_label(void) {
    int label = next_label;
    next_label = next_label + 1;
    return label;
}

/* Convertit le type interne en texte pour les messages d'erreur. */
static const char *type_name(Type type) {
    return type == TYPE_INTEGER ? "integer" : "char";
}

/* Recherche une variable dans la table des symboles. */
static Symbol *find_symbol(const char *name) {
    int i;

    for (i = 0; i < symbol_count; i = i + 1) {
        if (strcmp(symbol_table[i].name, name) == 0) {
            return &symbol_table[i];
        }
    }
    return NULL;
}

/* Ajoute une déclaration et refuse les doublons. */
static void declare_symbol(const char *name, Type type) {
    if (find_symbol(name) != NULL) {
        semantic_error_identifier("identificateur deja declare", name);
    }
    if (symbol_count == MAX_SYMBOLS) {
        fprintf(stderr, "Erreur semantique ligne %d : table des symboles pleine\n",
                get_line());
        exit(1);
    }
    strcpy(symbol_table[symbol_count].name, name);
    symbol_table[symbol_count].type = type;
    symbol_count = symbol_count + 1;
}

/* Vérifie qu'une variable existe avant de l'utiliser. */
static Symbol *require_symbol(const char *name) {
    Symbol *symbol = find_symbol(name);

    if (symbol == NULL) {
        semantic_error_identifier("identificateur non declare", name);
    }
    return symbol;
}

/* Copie le nom courant avant de demander le token suivant au lexer. */
static void copy_current_identifier(char *destination) {
    if (tok != T_ID) {
        syntax_error("id");
    }
    strcpy(destination, lexeme);
    advance_token();
}

/* Reconnaît integer ou char et renvoie le type correspondant. */
static Type parse_type(void) {
    Type result;

    if (tok == T_INTEGER) {
        result = TYPE_INTEGER;
    } else if (tok == T_CHAR) {
        result = TYPE_CHAR;
    } else {
        syntax_error("type");
        result = TYPE_INTEGER;
    }
    advance_token();
    return result;
}

/* Lit une liste d'identificateurs avant de connaître leur type. */
static int parse_identifier_list(char names[][MAX_IDENTIFIER_LENGTH]) {
    int count = 0;

    if (tok != T_ID) {
        syntax_error("id");
    }
    while (1) {
        if (count == MAX_DECLARATION_IDS) {
            semantic_error("liste d'identificateurs trop longue");
        }
        strcpy(names[count], lexeme);
        count = count + 1;
        advance_token();
        if (tok != T_VIR) {
            break;
        }
        advance_token();
        if (tok != T_ID) {
            syntax_error("id");
        }
    }
    return count;
}

static void declarations(void) {
    char names[MAX_DECLARATION_IDS][MAX_IDENTIFIER_LENGTH];

    if (tok != T_VAR) {
        return;
    }
    /* Le sujet et l'exemple acceptent plusieurs déclarations après var. */
    while (tok == T_VAR || tok == T_ID) {
        int count;
        int i;
        Type type;

        if (tok == T_VAR) {
            advance_token();
        }
        count = parse_identifier_list(names);
        consume(T_DP);
        type = parse_type();
        consume(T_PV);
        for (i = 0; i < count; i = i + 1) {
            declare_symbol(names[i], type);
        }
    }
}

static Type factor(void);
static Type term(void);
static Type simple_expression(void);
static Type expression(void);
static void instruction(void);

/* Facteur : identificateur, nombre, parenthèses ou not facteur. */
static Type factor(void) {
    Type result;

    if (tok == T_ID) {
        char name[MAX_IDENTIFIER_LENGTH];
        Symbol *symbol;

        strcpy(name, lexeme);
        symbol = require_symbol(name);
        result = symbol->type;
        emit("LOAD %s", name);
        advance_token();
        return result;
    }
    if (tok == T_NB) {
        emit("PUSHI %d", attribut);
        advance_token();
        return TYPE_INTEGER;
    }
    if (tok == T_PO) {
        advance_token();
        result = simple_expression();
        consume(T_PF);
        return result;
    }
    if (tok == T_NOT) {
        advance_token();
        result = factor();
        if (result != TYPE_INTEGER) {
            semantic_error("l'operateur not exige une expression integer");
        }
        emit("NOT");
        return TYPE_INTEGER;
    }
    syntax_error("facteur");
    return TYPE_INTEGER;
}

/* Terme : facteurs reliés par *, /, % ou &&. */
static Type term(void) {
    Type left = factor();

    while (tok == T_OPMUL) {
        int operator_code = attribut;
        Type right;

        advance_token();
        right = factor();
        if (operator_code == A_AND) {
            if (left != TYPE_INTEGER || right != TYPE_INTEGER) {
                semantic_error("l'operateur && exige deux expressions integer");
            }
            emit("AND");
        } else {
            if (left != TYPE_INTEGER || right != TYPE_INTEGER) {
                semantic_error("les operateurs *, / et % exigent deux expressions integer");
            }
            if (operator_code == A_MULT) emit("MUL");
            if (operator_code == A_DIV) emit("DIV");
            if (operator_code == A_MOD) emit("MOD");
        }
        left = TYPE_INTEGER;
    }
    return left;
}

/* Expression simple : termes reliés par +, - ou ||. */
static Type simple_expression(void) {
    Type left = term();

    while (tok == T_OPADD) {
        int operator_code = attribut;
        Type right;

        advance_token();
        right = term();
        if (operator_code == A_OR) {
            if (left != TYPE_INTEGER || right != TYPE_INTEGER) {
                semantic_error("l'operateur || exige deux expressions integer");
            }
            emit("OR");
        } else {
            if (left != TYPE_INTEGER || right != TYPE_INTEGER) {
                semantic_error("les operateurs + et - exigent deux expressions integer");
            }
            if (operator_code == A_ADD) emit("ADD");
            if (operator_code == A_SUB) emit("SUB");
        }
        left = TYPE_INTEGER;
    }
    return left;
}

/* Expression complète : expression simple éventuellement comparée à une autre. */
static Type expression(void) {
    Type left = simple_expression();

    if (tok == T_OPREL) {
        int operator_code = attribut;
        Type right;

        advance_token();
        right = simple_expression();
        if (left != right) {
            semantic_error("les deux operandes d'une comparaison doivent avoir le meme type");
        }
        if (operator_code == A_EGL) emit("CMP_EQ");
        if (operator_code == A_DF) emit("CMP_NE");
        if (operator_code == A_PPQ) emit("CMP_LT");
        if (operator_code == A_PPE) emit("CMP_LE");
        if (operator_code == A_PGQ) emit("CMP_GT");
        if (operator_code == A_PGE) emit("CMP_GE");
        return TYPE_INTEGER;
    }
    return left;
}

/* Analyse read/readln/write/writeln et produit les instructions de pile. */
static void input_or_output(int instruction_token) {
    char name[MAX_IDENTIFIER_LENGTH];

    advance_token();
    consume(T_PO);
    copy_current_identifier(name);
    require_symbol(name);
    consume(T_PF);
    if (instruction_token == T_READ || instruction_token == T_READLN) {
        emit("READ");
        emit("STORE %s", name);
    } else {
        emit("LOAD %s", name);
        if (instruction_token == T_WRITE) {
            emit("WRITE");
        } else {
            emit("WRITELN");
        }
    }
}

/* Analyse une instruction et génère son code, notamment ses labels de contrôle. */
static void instruction(void) {
    if (tok == T_ID) {
        char name[MAX_IDENTIFIER_LENGTH];
        Symbol *symbol;
        Type value_type;

        strcpy(name, lexeme);
        symbol = require_symbol(name);
        advance_token();
        consume(T_AFF);
        value_type = simple_expression();
        if (symbol->type != value_type) {
            char message[160];
            snprintf(message, sizeof(message),
                     "affectation incompatible: %s attend %s",
                     name, type_name(symbol->type));
            semantic_error(message);
        }
        emit("STORE %s", name);
        return;
    }
    if (tok == T_IF) {
        int label_else;
        int label_end;
        Type condition;

        advance_token();
        condition = expression();
        if (condition != TYPE_INTEGER) {
            semantic_error("la condition de if doit etre de type integer");
        }
        label_else = new_label();
        label_end = new_label();
        consume(T_THEN);
        emit("JZ L%d", label_else);
        instruction();
        consume(T_ELSE);
        emit("JMP L%d", label_end);
        emit("L%d:", label_else);
        instruction();
        emit("L%d:", label_end);
        return;
    }
    if (tok == T_WHILE) {
        int label_start;
        int label_end;
        Type condition;

        label_start = new_label();
        label_end = new_label();
        emit("L%d:", label_start);
        advance_token();
        condition = expression();
        if (condition != TYPE_INTEGER) {
            semantic_error("la condition de while doit etre de type integer");
        }
        consume(T_DO);
        emit("JZ L%d", label_end);
        instruction();
        emit("JMP L%d", label_start);
        emit("L%d:", label_end);
        return;
    }
    if (tok == T_READ || tok == T_READLN || tok == T_WRITE || tok == T_WRITELN) {
        input_or_output(tok);
        return;
    }
    syntax_error("instruction");
}

/* Analyse le bloc begin ... end et ses instructions séparées par ';'. */
static void compound_instruction(void) {
    consume(T_BEGIN);
    if (tok != T_END) {
        instruction();
        while (tok == T_PV) {
            advance_token();
            instruction();
        }
    }
    consume(T_END);
}

/* Point d'entrée du parser et des phases sémantique et de génération. */
void parse(void) {
    symbol_count = 0;
    intermediate_line_count = 0;
    next_label = 0;

    advance_token();
    consume(T_PROGRAM);
    consume(T_ID);
    consume(T_PV);
    declarations();
    compound_instruction();
    consume(T_PT);
    if (tok != T_EOF) {
        syntax_error("EOF");
    }

    printf("Analyse syntaxique reussie.\n");
    printf("Analyse semantique reussie.\n");
    printf("Code intermediaire (machine a pile) :\n");
    for (int i = 0; i < intermediate_line_count; i = i + 1) {
        printf("%03d  %s\n", i, intermediate_code[i]);
    }
}
