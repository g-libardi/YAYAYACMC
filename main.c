#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <errno.h>

#include "semantic/semantic.h"
#include "symtab/symtab_dump.h"
#include "ir/ir_gen.h"

extern FILE* yyin;
extern int yylex(void);
extern int yyparse(void);
extern int parser_error_count;

int lexer_emit_tokens = 0;

typedef struct ASTNode ASTNode;
extern ASTNode* parser_ast_root;
void ast_free(ASTNode* n);
int ast_write_dot(const ASTNode* root, const char* path);

/**
 * Imprime o "help" de linha de comando.
 */
static void print_usage(const char* prog) {
    fprintf(stderr,
            "Usage: %s [flags] <filename> [flags]\n"
            "\n"
            "Flags:\n"
            "  --lex, --scan       Run lexer only (no parsing)\n"
            "  --tokens            Print token stream to stdout\n"
            "  -h, --help          Show this help\n",
            prog);
}

/**
 * Orquestra o pipeline (léxico -> sintático -> semântico -> IR) conforme as flags,
 * gerando artefatos em `./out` quando aplicável.
 */
int main(int argc, char* argv[]) {
    const char* filename = NULL;
    bool run_lexer_only = false;

    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        if (!a || a[0] == '\0') continue;

        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }

        if (strcmp(a, "--tokens") == 0) {
            lexer_emit_tokens = 1;
            continue;
        }

        if (strcmp(a, "--lex") == 0 || strcmp(a, "--scan") == 0) {
            run_lexer_only = true;
            continue;
        }

        if (a[0] == '-') {
            fprintf(stderr, "Error: Unknown flag %s\n", a);
            print_usage(argv[0]);
            return 1;
        }

        if (filename) {
            fprintf(stderr, "Error: Multiple input files provided (%s, %s)\n", filename, a);
            print_usage(argv[0]);
            return 1;
        }
        filename = a;
    }

    if (!filename) {
        print_usage(argv[0]);
        return 1;
    }

    yyin = fopen(filename, "r");
    if (!yyin) {
        fprintf(stderr, "Error: Could not open file %s\n", filename);
        return 1;
    }

    int rc = 0;
    if (run_lexer_only) {
        while (yylex() != 0) {
        }
        rc = 0;
    } else {
        rc = yyparse();
    }

    int sem_errors = 0;
    Symtab symtab;
    int symtab_ok = 0;
    if (!run_lexer_only && rc == 0 && parser_error_count == 0 && parser_ast_root) {
        sem_errors = semantic_analyze(parser_ast_root, &symtab);
        symtab_ok = 1;
    }

    fclose(yyin);

    if (!run_lexer_only) {
        if (mkdir("out", 0755) != 0 && errno != EEXIST) {
            fprintf(stderr, "Error: Could not create ./out directory\n");
            return 1;
        }
        ast_write_dot(parser_ast_root, "out/ast.dot");
        if (rc == 0 && parser_error_count == 0 && sem_errors == 0 && symtab_ok) {
            FILE* sf = fopen("out/symtab.txt", "w");
            if (sf) {
                symtab_dump(sf, &symtab);
                fclose(sf);
            }

            IRProgram ir;
            ir_init(&ir);
            ir_generate(parser_ast_root, &ir);
            ir_write_file(&ir, "out/ir.quad");

            puts("=== SYMBOL TABLE ===");
            symtab_dump(stdout, &symtab);
            puts("=== AST (dot) ===");
            puts("out/ast.dot");
            puts("=== IR (quadruples) ===");
            ir_write_stream(&ir, stdout);
            ir_free(&ir);
        }
        ast_free(parser_ast_root);
        parser_ast_root = NULL;
    }

    if (symtab_ok) {
        symtab_free(&symtab);
    }
    return (rc == 0 && parser_error_count == 0 && sem_errors == 0) ? 0 : 1;
}

