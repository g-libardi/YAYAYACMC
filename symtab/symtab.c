#include "symtab.h"
#include <stdlib.h>
#include <string.h>

/**
 * Cria um novo escopo encadeado ao escopo pai.
 */
static Scope* new_scope(Scope* parent) {
    Scope* s = (Scope*)calloc(1, sizeof(Scope));
    if (!s) return NULL;
    s->parent = parent;
    s->depth = parent ? parent->depth + 1 : 0;
    return s;
}

/**
 * Aloca e inicializa um símbolo com metadados básicos.
 */
static Symbol* new_symbol(const char* name, SymbolKind kind, CType type, int line, int depth) {
    Symbol* s = (Symbol*)calloc(1, sizeof(Symbol));
    if (!s) return NULL;
    s->name = strdup(name ? name : "");
    s->kind = kind;
    s->type = type;
    s->line = line;
    s->depth = depth;
    s->array_size = -1;
    return s;
}

/**
 * Inicializa a tabela de símbolos e cria o escopo global.
 */
void symtab_init(Symtab* st) {
    st->top = NULL;
    st->all = NULL;
    symtab_enter_scope(st);
}

/**
 * Libera todos os símbolos e escopos associados à tabela.
 */
void symtab_free(Symtab* st) {
    while (st->top) {
        symtab_exit_scope(st);
    }
    Symbol* it = st->all;
    while (it) {
        Symbol* next = it->next_all;
        free(it->name);
        free(it->params);
        free(it);
        it = next;
    }
    st->all = NULL;
}

/**
 * Abre um novo escopo no topo da pilha.
 */
void symtab_enter_scope(Symtab* st) {
    st->top = new_scope(st->top);
}

/**
 * Fecha o escopo corrente.
 */
void symtab_exit_scope(Symtab* st) {
    if (!st || !st->top) return;
    Scope* scope = st->top;
    st->top = scope->parent;
    free(scope);
}

/**
 * Procura um símbolo por nome caminhando do escopo mais interno ao global.
 */
const Symbol* symtab_lookup(const Symtab* st, const char* name) {
    if (!st || !name) return NULL;
    for (Scope* s = st->top; s; s = s->parent) {
        for (Symbol* it = s->symbols; it; it = it->next_in_scope) {
            if (strcmp(it->name, name) == 0) return it;
        }
    }
    return NULL;
}

/**
 * Procura um símbolo apenas no escopo atual.
 */
const Symbol* symtab_lookup_current(const Symtab* st, const char* name) {
    if (!st || !st->top || !name) return NULL;
    for (Symbol* it = st->top->symbols; it; it = it->next_in_scope) {
        if (strcmp(it->name, name) == 0) return it;
    }
    return NULL;
}

/**
 * Registra um símbolo no escopo atual e na lista global de símbolos alocados.
 */
static int declare_symbol(Symtab* st, Symbol* sym) {
    if (!st || !st->top || !sym) return 0;
    if (symtab_lookup_current(st, sym->name)) return 0;
    sym->next_in_scope = st->top->symbols;
    st->top->symbols = sym;
    sym->next_all = st->all;
    st->all = sym;
    return 1;
}

/**
 * Declara uma variável escalar no escopo atual.
 */
int symtab_declare_var(Symtab* st, const char* name, CType type, int line) {
    Symbol* s = new_symbol(name, SYM_VAR, type, line, st && st->top ? st->top->depth : 0);
    return declare_symbol(st, s);
}

/**
 * Declara um array no escopo atual, com tamanho opcional (p.ex. -1 para desconhecido).
 */
int symtab_declare_array(Symtab* st, const char* name, CType type, int array_size, int line) {
    Symbol* s = new_symbol(name, SYM_ARRAY, type, line, st && st->top ? st->top->depth : 0);
    if (!s) return 0;
    s->array_size = array_size;
    return declare_symbol(st, s);
}

/**
 * Declara uma função no escopo atual, copiando a assinatura de parâmetros.
 */
int symtab_declare_func(Symtab* st, const char* name, CType ret_type, const ParamSig* params, int param_count, int line) {
    Symbol* s = new_symbol(name, SYM_FUNC, ret_type, line, st && st->top ? st->top->depth : 0);
    if (!s) return 0;
    if (param_count > 0 && params) {
        s->params = (ParamSig*)calloc((size_t)param_count, sizeof(ParamSig));
        if (!s->params) return 0;
        memcpy(s->params, params, (size_t)param_count * sizeof(ParamSig));
        s->param_count = param_count;
    }
    return declare_symbol(st, s);
}

/**
 * Indica se um nome é reservado para funções builtin do runtime alvo.
 */
int symtab_is_builtin_name(const char* name) {
    if (!name) return 0;
    return strcmp(name, "input") == 0 || strcmp(name, "output") == 0;
}

/**
 * Insere na tabela as declarações das funções builtin suportadas.
 */
void symtab_define_builtins(Symtab* st) {
    ParamSig out_params[1];
    out_params[0].type = TYPE_INT;
    out_params[0].is_array = 0;
    symtab_declare_func(st, "input", TYPE_INT, NULL, 0, 0);
    symtab_declare_func(st, "output", TYPE_VOID, out_params, 1, 0);
}



