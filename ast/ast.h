#ifndef AST_H
#define AST_H

typedef enum {
    AST_PROGRAM,
    AST_DECL_LIST,
    AST_VAR_DECL,
    AST_FUN_DECL,
    AST_PARAM,
    AST_COMPOUND_STMT,
    AST_STMT_LIST,
    AST_EXPR_STMT,
    AST_SELECTION_STMT,
    AST_ITERATION_STMT,
    AST_RETURN_STMT,
    AST_ASSIGN_EXPR,
    AST_SIMPLE_EXPR,
    AST_ADD_EXPR,
    AST_TERM,
    AST_FACTOR,
    AST_CALL,
    AST_VAR,
    AST_NUM,
    AST_ID
} ASTKind;

typedef enum {
    TYPE_INT,
    TYPE_VOID
} CType;

typedef struct ASTNode ASTNode;

struct ASTNode {
    ASTKind kind;
    int line;
    CType ctype;

    char* text;

    ASTNode* left;
    ASTNode* right;
    ASTNode* next;
};

/**
 * Aloca e inicializa um nó de AST.
 */
ASTNode* ast_new(ASTKind kind, int line);

/**
 * Aloca um nó de AST e copia o texto para dentro do nó.
 */
ASTNode* ast_new_text(ASTKind kind, int line, const char* text);

/**
 * Libera uma árvore/lista de AST (incluindo `text` e subestruturas).
 */
void ast_free(ASTNode* n);

/**
 * Concatena um item ao final de uma lista encadeada via `next`.
 *
 * Retorna a cabeça da lista resultante.
 */
ASTNode* ast_list_append(ASTNode* list, ASTNode* item);

#endif


