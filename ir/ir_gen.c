#include "ir_gen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* place;
    int is_addressable;
    int is_array_ref;
} ExprRes;

/**
 * Converte o tipo semântico para o nome usado nos marcadores de função do IR.
 */
static const char* kind_to_type(CType t) {
    return t == TYPE_VOID ? "void" : "int";
}

/**
 * Mapeia o lexema de operador relacional para o opcode canônico do IR.
 */
static const char* relop_to_op(const char* s) {
    if (!s) return "EQUAL";
    if (strcmp(s, "<") == 0) return "LT";
    if (strcmp(s, "<=") == 0) return "LE";
    if (strcmp(s, ">") == 0) return "GT";
    if (strcmp(s, ">=") == 0) return "GE";
    if (strcmp(s, "==") == 0) return "EQUAL";
    if (strcmp(s, "!=") == 0) return "NOTEQUAL";
    return "EQUAL";
}

/**
 * Mapeia operadores aritméticos para operadores do IR.
 */
static const char* binop_to_op(const char* s) {
    if (!s) return "ADD";
    if (strcmp(s, "+") == 0) return "ADD";
    if (strcmp(s, "-") == 0) return "SUB";
    if (strcmp(s, "*") == 0) return "MUL";
    if (strcmp(s, "/") == 0) return "DIV";
    return "ADD";
}

static ExprRes gen_expr(const ASTNode* e, IRProgram* ir);
static void gen_stmt(const ASTNode* s, IRProgram* ir);

/**
 * Constrói um resultado de expressão com metadados zerados.
 */
static ExprRes make_res(char* place) {
    ExprRes r;
    r.place = place;
    r.is_addressable = 0;
    r.is_array_ref = 0;
    return r;
}

/**
 * Gera IR para uma referência de variável (com ou sem indexação).
 */
static ExprRes gen_var(const ASTNode* v, IRProgram* ir) {
    ExprRes r = make_res(NULL);
    if (!v || v->kind != AST_VAR || !v->left || !v->left->text) return r;
    const char* name = v->left->text;
    if (!v->right) {
        r.place = strdup(name);
        r.is_addressable = 1;
        r.is_array_ref = 1; /* may be array ref; semantic already validated */
        return r;
    }

    ExprRes idx = gen_expr(v->right, ir);
    char* t_off = ir_new_temp(ir);
    ir_emit(ir, "MUL", t_off, idx.place, "4");

    char* t_val = ir_new_temp(ir);
    ir_emit(ir, "=[]", t_val, name, t_off);

    free(idx.place);
    free(t_off);

    r.place = t_val;
    r.is_addressable = 0;
    r.is_array_ref = 0;
    return r;
}

/**
 * Gera IR para chamada de função, incluindo passagem de parâmetros.
 */
static ExprRes gen_call(const ASTNode* c, IRProgram* ir) {
    ExprRes r = make_res(NULL);
    if (!c || c->kind != AST_CALL || !c->left || !c->left->text) return r;
    const char* fname = c->left->text;

    int argc = 0;
    for (const ASTNode* a = c->right; a; a = a->next) argc++;

    for (const ASTNode* a = c->right; a; a = a->next) {
        if (a->kind == AST_VAR && a->right == NULL && a->left && a->left->text) {
            ir_emit(ir, "PARAM", a->left->text, "-", "-");
        } else {
            ExprRes ar = gen_expr(a, ir);
            ir_emit(ir, "PARAM", ar.place, "-", "-");
            free(ar.place);
        }
    }

    char argc_buf[32];
    snprintf(argc_buf, sizeof(argc_buf), "%d", argc);

    char* t = ir_new_temp(ir);
    ir_emit(ir, "CALL", t, fname, argc_buf);
    r.place = t;
    return r;
}

/**
 * Gera IR para expressões e devolve o local temporário onde o valor ficou materializado.
 */
static ExprRes gen_expr(const ASTNode* e, IRProgram* ir) {
    ExprRes r = make_res(NULL);
    if (!e) return r;
    switch (e->kind) {
        case AST_NUM:
            r.place = e->text ? strdup(e->text) : strdup("0");
            return r;
        case AST_VAR:
            return gen_var(e, ir);
        case AST_CALL:
            return gen_call(e, ir);
        case AST_ASSIGN_EXPR: {
            /* left is VAR, right is expr */
            const ASTNode* lv = e->left;
            const ASTNode* rv = e->right;

            ExprRes rr = gen_expr(rv, ir);

            if (lv && lv->kind == AST_VAR && lv->left && lv->left->text) {
                const char* name = lv->left->text;
                if (!lv->right) {
                    ir_emit(ir, "ASSIGN", name, rr.place, "-");
                } else {
                    ExprRes idx = gen_expr(lv->right, ir);
                    char* t_off = ir_new_temp(ir);
                    ir_emit(ir, "MUL", t_off, idx.place, "4");
                    ir_emit(ir, "[]=", name, t_off, rr.place);
                    free(idx.place);
                    free(t_off);
                }
            }

            r.place = strdup(rr.place);
            free(rr.place);
            return r;
        }
        case AST_SIMPLE_EXPR:
        case AST_ADD_EXPR:
        case AST_TERM: {
            ExprRes a = gen_expr(e->left, ir);
            ExprRes b = gen_expr(e->right, ir);
            char* t = ir_new_temp(ir);
            const char* op = (e->kind == AST_SIMPLE_EXPR) ? relop_to_op(e->text) : binop_to_op(e->text);
            ir_emit(ir, op, t, a.place, b.place);
            free(a.place);
            free(b.place);
            r.place = t;
            return r;
        }
        default:
            r.place = strdup("0");
            return r;
    }
}

/**
 * Gera IR para uma lista linear de statements encadeados via next.
 */
static void gen_stmt_list(const ASTNode* list, IRProgram* ir) {
    for (const ASTNode* s = list; s; s = s->next) {
        gen_stmt(s, ir);
    }
}

/**
 * Gera IR para um bloco composto.
 */
static void gen_compound(const ASTNode* c, IRProgram* ir) {
    if (!c || c->kind != AST_COMPOUND_STMT) return;
    /* locals are in c->left (VAR_DECL list); we ignore ALLOC in this stage */
    gen_stmt_list(c->right, ir);
}

/**
 * Gera IR para statements (expressão, return, if/else, while e blocos).
 * Implementa fluxo de controle com labels e saltos (`IFF`, `GOTO`, `LAB`) e segue
 * a convenção de `RET` para retorno com/sem valor.
 */
static void gen_stmt(const ASTNode* s, IRProgram* ir) {
    if (!s) return;
    switch (s->kind) {
        case AST_EXPR_STMT: {
            if (s->left) {
                ExprRes r = gen_expr(s->left, ir);
                free(r.place);
            }
            break;
        }
        case AST_RETURN_STMT: {
            if (s->left) {
                ExprRes r = gen_expr(s->left, ir);
                ir_emit(ir, "RET", r.place, "-", "-");
                free(r.place);
            } else {
                ir_emit(ir, "RET", "-", "-", "-");
            }
            break;
        }
        case AST_SELECTION_STMT: {
            ExprRes cond = gen_expr(s->left, ir);
            char* l_else = ir_new_label(ir);
            char* l_end = ir_new_label(ir);
            ir_emit(ir, "IFF", cond.place, l_else, "-");
            free(cond.place);

            if (s->right) gen_stmt(s->right, ir);
            ir_emit(ir, "GOTO", l_end, "-", "-");
            ir_emit(ir, "LAB", l_else, "-", "-");
            if (s->right && s->right->next) gen_stmt(s->right->next, ir);
            ir_emit(ir, "LAB", l_end, "-", "-");

            free(l_else);
            free(l_end);
            break;
        }
        case AST_ITERATION_STMT: {
            char* l_head = ir_new_label(ir);
            char* l_end = ir_new_label(ir);
            ir_emit(ir, "LAB", l_head, "-", "-");
            ExprRes cond = gen_expr(s->left, ir);
            ir_emit(ir, "IFF", cond.place, l_end, "-");
            free(cond.place);
            if (s->right) gen_stmt(s->right, ir);
            ir_emit(ir, "GOTO", l_head, "-", "-");
            ir_emit(ir, "LAB", l_end, "-", "-");
            free(l_head);
            free(l_end);
            break;
        }
        case AST_COMPOUND_STMT:
            gen_compound(s, ir);
            break;
        default:
            break;
    }
}

/**
 * Emite a moldura IR de uma função: início, corpo e marcador de fim.
 * O corpo é gerado a partir do bloco composto associado ao nó de função.
 */
static void gen_fun(const ASTNode* f, IRProgram* ir) {
    if (!f || f->kind != AST_FUN_DECL || !f->left || !f->left->text) return;
    const char* name = f->left->text;
    ir_emit(ir, "FUN", kind_to_type(f->ctype), name, "-");

    const ASTNode* body = f->left->next;
    if (body && body->kind == AST_COMPOUND_STMT) {
        gen_compound(body, ir);
    }

    ir_emit(ir, "END", name, "-", "-");
}

/**
 * Ponto de entrada da geração de IR a partir da AST.
 */
void ir_generate(const ASTNode* root, IRProgram* out) {
    if (!root || root->kind != AST_PROGRAM) return;
    for (const ASTNode* d = root->left; d; d = d->next) {
        if (d->kind == AST_FUN_DECL) {
            gen_fun(d, out);
        }
    }
}


