#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "../ast/ast.h"
#include "../symtab/symtab.h"

/**
 * Executa uma verificação semântica completa para a AST fornecida.
 */
int semantic_check(const ASTNode* root);

/**
 * Analisa semanticamente a AST e preenche a tabela de símbolos resultante.
 */
int semantic_analyze(const ASTNode* root, Symtab* out_symtab);

#endif


