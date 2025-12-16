#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "../ast/ast.h"
#include "../symtab/symtab.h"

int semantic_check(const ASTNode* root);
int semantic_analyze(const ASTNode* root, Symtab* out_symtab);

#endif


