#include "semantic.h"
#include "../symtab/symtab.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    CType type;
    int is_array_ref;
    int is_lvalue;
    int had_error;
} TypeInfo;

/**
 * Reporta um erro semântico e incrementa o contador de erros.
 */
static void sem_error(const char* id, int line, int* count) {
    fprintf(stderr, "ERRO SEMANTICO: identificador ''%s'' - LINHA: %d\n", id ? id : "?", line);
    (*count)++;
}

/**
 * Retorna o último nó de uma lista encadeada.
 */
static const ASTNode* last_in_list(const ASTNode* n) {
    const ASTNode* cur = n;
    while (cur && cur->next) cur = cur->next;
    return cur;
}

/**
 * Extrai o nome de um nó AST_ID e escreve em `out`.
 */
static int ast_id_name(const ASTNode* idn, const char** out) {
    if (!idn || idn->kind != AST_ID || !idn->text) return 0;
    *out = idn->text;
    return 1;
}

/**
 * Obtém um identificador "primário" associado a um nó para mensagens de erro.
 */
static const char* primary_identifier(const ASTNode* n) {
    if (!n) return NULL;
    if (n->kind == AST_VAR && n->left && n->left->kind == AST_ID) return n->left->text;
    if (n->kind == AST_CALL && n->left && n->left->kind == AST_ID) return n->left->text;
    if (n->kind == AST_ID) return n->text;
    return NULL;
}

/**
 * Constrói um TypeInfo marcando estado de erro.
 */
static TypeInfo type_error(void) {
    TypeInfo t;
    t.type = TYPE_INT;
    t.is_array_ref = 0;
    t.is_lvalue = 0;
    t.had_error = 1;
    return t;
}

static TypeInfo check_expr(const ASTNode* n, Symtab* st, int* errors);

static void check_stmt_list(const ASTNode* list, Symtab* st, int* errors);

/**
 * Registra uma declaração de variável (ou array) no escopo atual.
 */
static void declare_var_decl(const ASTNode* decl, Symtab* st, int* errors) {
    const char* name = NULL;
    if (!decl || decl->kind != AST_VAR_DECL || !decl->left || !ast_id_name(decl->left, &name)) return;

    int is_array = (decl->right != NULL);
    int ok = 0;
    if (is_array) {
        int size = -1;
        if (decl->right && decl->right->kind == AST_NUM && decl->right->text) {
            size = atoi(decl->right->text);
        }
        ok = symtab_declare_array(st, name, decl->ctype, size, decl->line);
    } else {
        ok = symtab_declare_var(st, name, decl->ctype, decl->line);
    }
    if (!ok) {
        sem_error(name, decl->line, errors);
    }
}

/**
 * Declara parâmetros formais no escopo atual.
 */
static void declare_params(const ASTNode* params, Symtab* st, int* errors) {
    for (const ASTNode* p = params; p; p = p->next) {
        if (p->kind != AST_PARAM || !p->left) continue;
        const char* name = NULL;
        if (!ast_id_name(p->left, &name)) continue;
        int is_array = (p->right != NULL);
        int ok = 0;
        if (is_array) ok = symtab_declare_array(st, name, p->ctype, -1, p->line);
        else ok = symtab_declare_var(st, name, p->ctype, p->line);
        if (!ok) sem_error(name, p->line, errors);
    }
}

/**
 * Converte uma lista de parâmetros de AST para uma assinatura compacta (`ParamSig`).
 */
static ParamSig* params_to_sig(const ASTNode* params, int* out_count) {
    int n = 0;
    for (const ASTNode* p = params; p; p = p->next) n++;
    *out_count = n;
    if (n == 0) return NULL;
    ParamSig* sig = (ParamSig*)calloc((size_t)n, sizeof(ParamSig));
    if (!sig) return NULL;
    int i = 0;
    for (const ASTNode* p = params; p; p = p->next) {
        sig[i].type = p->ctype;
        sig[i].is_array = (p->right != NULL) ? 1 : 0;
        i++;
    }
    return sig;
}

/**
 * Verifica um bloco composto: declarações locais + lista de statements.
 *
 * Pode opcionalmente criar um novo escopo, permitindo reutilizar a lógica tanto para
 * corpo de função (escopo já aberto) quanto para blocos aninhados (escopo novo).
 */
static void check_compound(const ASTNode* compound, Symtab* st, int* errors, int enter_new_scope) {
    if (!compound || compound->kind != AST_COMPOUND_STMT) return;
    if (enter_new_scope) symtab_enter_scope(st);

    for (const ASTNode* d = compound->left; d; d = d->next) {
        declare_var_decl(d, st, errors);
    }

    check_stmt_list(compound->right, st, errors);

    if (enter_new_scope) symtab_exit_scope(st);
}

/**
 * Verifica um statement individual (efeitos, tipos e subestruturas).
 */
static void check_stmt(const ASTNode* s, Symtab* st, int* errors) {
    if (!s) return;
    switch (s->kind) {
        case AST_EXPR_STMT:
            if (s->left) (void)check_expr(s->left, st, errors);
            break;
        case AST_RETURN_STMT:
            if (s->left) (void)check_expr(s->left, st, errors);
            break;
        case AST_SELECTION_STMT:
            if (s->left) (void)check_expr(s->left, st, errors);
            if (s->right) check_stmt(s->right, st, errors);
            if (s->right && s->right->next) check_stmt(s->right->next, st, errors);
            break;
        case AST_ITERATION_STMT:
            if (s->left) (void)check_expr(s->left, st, errors);
            if (s->right) check_stmt(s->right, st, errors);
            break;
        case AST_COMPOUND_STMT:
            check_compound(s, st, errors, 1);
            break;
        default:
            break;
    }
}

/**
 * Verifica uma lista encadeada de statements.
 */
static void check_stmt_list(const ASTNode* list, Symtab* st, int* errors) {
    for (const ASTNode* s = list; s; s = s->next) {
        check_stmt(s, st, errors);
    }
}

/**
 * Valida o uso de uma variável na forma de expressão (simples ou indexada).
 */
static TypeInfo check_var(const ASTNode* v, Symtab* st, int* errors) {
    TypeInfo t = type_error();
    if (!v || v->kind != AST_VAR || !v->left) return t;
    const char* name = NULL;
    if (!ast_id_name(v->left, &name)) return t;
    const Symbol* sym = symtab_lookup(st, name);
    if (!sym || (sym->kind != SYM_VAR && sym->kind != SYM_ARRAY)) {
        sem_error(name, v->line, errors);
        return t;
    }

    if (v->right) {
        if (sym->kind != SYM_ARRAY) {
            sem_error(name, v->line, errors);
        }
        TypeInfo idx = check_expr(v->right, st, errors);
        if (idx.type != TYPE_INT || idx.is_array_ref) {
            sem_error(name, v->line, errors);
        }
        t.type = TYPE_INT;
        t.is_array_ref = 0;
        t.is_lvalue = 1;
        t.had_error = 0;
        return t;
    }

    if (sym->kind == SYM_ARRAY) {
        t.type = TYPE_INT;
        t.is_array_ref = 1;
        t.is_lvalue = 0;
        t.had_error = 0;
        return t;
    }

    t.type = sym->type;
    t.is_array_ref = 0;
    t.is_lvalue = 1;
    t.had_error = 0;
    return t;
}

/**
 * Valida uma chamada de função: existência, aridade e compatibilidade de parâmetros.
 * Para parâmetros array, exige que o argumento seja uma referência a array (var sem índice),
 */
static TypeInfo check_call(const ASTNode* c, Symtab* st, int* errors) {
    TypeInfo t = type_error();
    if (!c || c->kind != AST_CALL || !c->left) return t;
    const char* name = NULL;
    if (!ast_id_name(c->left, &name)) return t;
    const Symbol* sym = symtab_lookup(st, name);
    if (!sym || sym->kind != SYM_FUNC) {
        sem_error(name, c->line, errors);
        return t;
    }

    int argc = 0;
    for (const ASTNode* a = c->right; a; a = a->next) argc++;
    if (argc != sym->param_count) {
        sem_error(name, c->line, errors);
    }

    int i = 0;
    for (const ASTNode* a = c->right; a; a = a->next, i++) {
        TypeInfo at = check_expr(a, st, errors);
        if (i < sym->param_count) {
            if (sym->params[i].is_array) {
                int ok = 0;
                if (a->kind == AST_VAR && a->right == NULL) {
                    const char* an = NULL;
                    if (a->left && ast_id_name(a->left, &an)) {
                        const Symbol* as = symtab_lookup(st, an);
                        ok = (as && as->kind == SYM_ARRAY);
                    }
                }
                if (!ok) sem_error(name, c->line, errors);
            } else {
                if (at.type != TYPE_INT || at.is_array_ref) sem_error(name, c->line, errors);
            }
        }
    }

    t.type = sym->type;
    t.is_array_ref = 0;
    t.is_lvalue = 0;
    t.had_error = 0;
    return t;
}

/**
 * Verifica uma expressão e retorna metadados de tipo/forma para validações.
 */
static TypeInfo check_expr(const ASTNode* n, Symtab* st, int* errors) {
    TypeInfo t = type_error();
    if (!n) return t;
    switch (n->kind) {
        case AST_NUM:
            t.type = TYPE_INT;
            t.is_array_ref = 0;
            t.is_lvalue = 0;
            t.had_error = 0;
            return t;
        case AST_VAR:
            return check_var(n, st, errors);
        case AST_CALL:
            return check_call(n, st, errors);
        case AST_ASSIGN_EXPR: {
            TypeInfo lt = check_expr(n->left, st, errors);
            TypeInfo rt = check_expr(n->right, st, errors);
            if (!lt.had_error && (!lt.is_lvalue || lt.is_array_ref)) {
                const char* id = primary_identifier(n->left);
                sem_error(id ? id : "=", n->line, errors);
            }
            if (!rt.had_error && (rt.type != TYPE_INT || rt.is_array_ref)) {
                const char* id = primary_identifier(n->right);
                if (!id) id = primary_identifier(n->left);
                sem_error(id ? id : "=", n->line, errors);
            }
            t.type = TYPE_INT;
            t.had_error = lt.had_error || rt.had_error;
            return t;
        }
        case AST_SIMPLE_EXPR:
        case AST_ADD_EXPR:
        case AST_TERM: {
            TypeInfo a = check_expr(n->left, st, errors);
            TypeInfo b = check_expr(n->right, st, errors);
            if (!a.had_error && !b.had_error &&
                (a.type != TYPE_INT || a.is_array_ref || b.type != TYPE_INT || b.is_array_ref)) {
                const char* id = primary_identifier(n->left);
                if (!id) id = primary_identifier(n->right);
                sem_error(id ? id : (n->text ? n->text : "op"), n->line, errors);
            }
            t.type = TYPE_INT;
            t.had_error = a.had_error || b.had_error;
            return t;
        }
        default:
            return t;
    }
}

/**
 * Verifica e registra uma declaração de função, incluindo escopo de parâmetros e corpo.
 * Impede redefinição de builtins e valida o corpo usando um escopo próprio.
 */
static void check_fun_decl(const ASTNode* f, Symtab* st, int* errors) {
    if (!f || f->kind != AST_FUN_DECL || !f->left) return;
    const char* name = NULL;
    if (!ast_id_name(f->left, &name)) return;

    if (symtab_is_builtin_name(name)) {
        sem_error(name, f->line, errors);
        return;
    }

    int pc = 0;
    ParamSig* sig = params_to_sig(f->right, &pc);
    if (!symtab_declare_func(st, name, f->ctype, sig, pc, f->line)) {
        sem_error(name, f->line, errors);
    }
    if (sig) free(sig);

    symtab_enter_scope(st);
    declare_params(f->right, st, errors);

    const ASTNode* body = f->left->next;
    if (body && body->kind == AST_COMPOUND_STMT) {
        check_compound(body, st, errors, 0);
    }

    symtab_exit_scope(st);
}

/**
 * Verifica todas as declarações globais do programa (variáveis e funções).
 */
static void check_global_decls(const ASTNode* decls, Symtab* st, int* errors) {
    for (const ASTNode* d = decls; d; d = d->next) {
        if (d->kind == AST_VAR_DECL) {
            declare_var_decl(d, st, errors);
        } else if (d->kind == AST_FUN_DECL) {
            check_fun_decl(d, st, errors);
        }
    }
}

/**
 * Enforça a regra específica para main.
 */
static void check_main_rule(const ASTNode* root, int* errors) {
    if (!root || root->kind != AST_PROGRAM) return;
    const ASTNode* decls = root->left;
    const ASTNode* last = last_in_list(decls);
    if (!last || last->kind != AST_FUN_DECL || last->ctype != TYPE_VOID) {
        sem_error("main", root->line, errors);
        return;
    }
    const char* name = NULL;
    if (!last->left || !ast_id_name(last->left, &name) || strcmp(name, "main") != 0) {
        sem_error("main", last->line, errors);
        return;
    }
    if (last->right != NULL) {
        sem_error("main", last->line, errors);
    }
}

/**
 * Executa análise semântica, inicializando a tabela de símbolos e registrando builtins.
 */
int semantic_analyze(const ASTNode* root, Symtab* out_symtab) {
    int errors = 0;
    if (!root || root->kind != AST_PROGRAM || !out_symtab) return 0;

    symtab_init(out_symtab);
    symtab_define_builtins(out_symtab);

    check_global_decls(root->left, out_symtab, &errors);
    check_main_rule(root, &errors);

    return errors;
}

/**
 * Wrapper de conveniência para análise semântica sem expor/retornar a tabela de símbolos.
 */
int semantic_check(const ASTNode* root) {
    Symtab st;
    int errors = semantic_analyze(root, &st);
    symtab_free(&st);
    return errors;
}


