#include "ast_dot.h"
#include <stdio.h>

/**
 * Converte o enum do tipo de nó para nome legível.
 */
static const char* kind_name(ASTKind k) {
    switch (k) {
        case AST_PROGRAM: return "PROGRAM";
        case AST_DECL_LIST: return "DECL_LIST";
        case AST_VAR_DECL: return "VAR_DECL";
        case AST_FUN_DECL: return "FUN_DECL";
        case AST_PARAM: return "PARAM";
        case AST_COMPOUND_STMT: return "COMPOUND_STMT";
        case AST_STMT_LIST: return "STMT_LIST";
        case AST_EXPR_STMT: return "EXPR_STMT";
        case AST_SELECTION_STMT: return "SELECTION_STMT";
        case AST_ITERATION_STMT: return "ITERATION_STMT";
        case AST_RETURN_STMT: return "RETURN_STMT";
        case AST_ASSIGN_EXPR: return "ASSIGN_EXPR";
        case AST_SIMPLE_EXPR: return "SIMPLE_EXPR";
        case AST_ADD_EXPR: return "ADD_EXPR";
        case AST_TERM: return "TERM";
        case AST_FACTOR: return "FACTOR";
        case AST_CALL: return "CALL";
        case AST_VAR: return "VAR";
        case AST_NUM: return "NUM";
        case AST_ID: return "ID";
        default: return "NODE";
    }
}

/**
 * Converte uma string para um formato seguro para uso em labels do DOT.
 */
static void dot_escape(FILE* f, const char* s) {
    for (const unsigned char* p = (const unsigned char*)s; p && *p; ++p) {
        if (*p == '"' || *p == '\\') fputc('\\', f);
        if (*p == '\n') {
            fputs("\\n", f);
        } else {
            fputc(*p, f);
        }
    }
}

/**
 * Emite a declaração de um nó no DOT.
 */
static void emit_node(FILE* f, const ASTNode* n) {
    if (!n) return;
    fprintf(f, "  n%p [label=\"%s", (void*)n, kind_name(n->kind));
    if (n->text && n->text[0]) {
        fputs("\\n", f);
        dot_escape(f, n->text);
    }
    fprintf(f, "\\n(line %d)\"];\n", n->line);
}

/**
 * Emite uma aresta no DOT entre dois nós, com um rótulo para indicar o papel do ponteiro.
 */
static void emit_edge(FILE* f, const ASTNode* from, const ASTNode* to, const char* label) {
    if (!from || !to) return;
    fprintf(f, "  n%p -> n%p [label=\"", (void*)from, (void*)to);
    dot_escape(f, label);
    fputs("\"];\n", f);
}

/**
 * Percorre a AST em profundidade, emitindo nós e conexões (left/right/next).
 *
 * A travessia segue os ponteiros estruturais do nó; caso exista compartilhamento de nós,
 * o DOT pode conter duplicação de declarações/arestas.
 */
static void walk(FILE* f, const ASTNode* n) {
    if (!n) return;
    emit_node(f, n);

    if (n->left) {
        walk(f, n->left);
        emit_edge(f, n, n->left, "left");
    }
    if (n->right) {
        walk(f, n->right);
        emit_edge(f, n, n->right, "right");
    }
    if (n->next) {
        walk(f, n->next);
        emit_edge(f, n, n->next, "next");
    }
}

/**
 * Serializa a AST em um arquivo DOT para inspeção visual (Graphviz).
 *
 * Retorna 1 em sucesso e 0 quando não é possível abrir/criar o arquivo.
 */
int ast_write_dot(const ASTNode* root, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return 0;
    fputs("digraph AST {\n", f);
    fputs("  node [shape=box];\n", f);
    if (root) walk(f, root);
    fputs("}\n", f);
    fclose(f);
    return 1;
}


