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

ASTNode* ast_new(ASTKind kind, int line);
ASTNode* ast_new_text(ASTKind kind, int line, const char* text);
void ast_free(ASTNode* n);

ASTNode* ast_list_append(ASTNode* list, ASTNode* item);

#endif


