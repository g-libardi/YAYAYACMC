#ifndef AST_DOT_H
#define AST_DOT_H

#include "ast.h"

/**
 * Escreve a AST no formato DOT (Graphviz) para visualização em um arquivo.
 */
int ast_write_dot(const ASTNode* root, const char* path);

#endif


