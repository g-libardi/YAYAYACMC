#ifndef IR_GEN_H
#define IR_GEN_H

#include "../ast/ast.h"
#include "ir.h"

void ir_generate(const ASTNode* root, IRProgram* out);

#endif



