#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "parser.h"

int main(int argc, char **argv) {
    FILE *fp;
    const char *nom = "exemple_code.txt";

    /* Le compilateur accepte au plus un fichier source en argument. */
    if (argc > 2) {
        fprintf(stderr, "Usage : %s [fichier.pas]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        nom = argv[1];
    }
    fp = fopen(nom, "r");
    if (!fp) {
        perror(nom);
        return 1;
    }

    /* Le lexer lit fp et le parser enchaîne les phases restantes. */
    lexer_init(fp);
    parse();
    fclose(fp);
    return 0;
}

