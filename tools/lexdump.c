#include <stdio.h>

extern FILE* yyin;
extern int yylex(void);

int lexer_emit_tokens = 1;

/**
 * Executa apenas a análise léxica e imprime o stream de tokens.
 */
int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        fprintf(stderr, "Error: Could not open file %s\n", argv[1]);
        return 1;
    }

    while (yylex() != 0) {
    }

    fclose(yyin);
    return 0;
}


