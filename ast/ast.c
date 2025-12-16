#include "ast.h"
#include <stdlib.h>
#include <string.h>

ASTNode* ast_new(ASTKind kind, int line) {
    ASTNode* n = (ASTNode*)calloc(1, sizeof(ASTNode));
    if (!n) return NULL;
    n->kind = kind;
    n->line = line;
    n->ctype = TYPE_INT;
    return n;
}

ASTNode* ast_new_text(ASTKind kind, int line, const char* text) {
    ASTNode* n = ast_new(kind, line);
    if (!n) return NULL;
    if (text) n->text = strdup(text);
    return n;
}

ASTNode* ast_list_append(ASTNode* list, ASTNode* item) {
    if (!item) return list;
    if (!list) return item;
    ASTNode* p = list;
    while (p->next) p = p->next;
    p->next = item;
    return list;
}

void ast_free(ASTNode* n) {
    while (n) {
        ASTNode* next = n->next;
        if (n->text) free(n->text);
        if (n->left) ast_free(n->left);
        if (n->right) ast_free(n->right);
        free(n);
        n = next;
    }
}


