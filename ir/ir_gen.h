#ifndef IR_GEN_H
#define IR_GEN_H

#include "../ast/ast.h"
#include "ir.h"

/**
 * Gera um programa IR (quadruplas) a partir da AST já validada.
 */
void ir_generate(const ASTNode* root, IRProgram* out);

#endif



