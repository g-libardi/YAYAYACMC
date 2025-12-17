#ifndef SYMTAB_H
#define SYMTAB_H

#include "../ast/ast.h"

typedef enum {
    SYM_VAR,
    SYM_ARRAY,
    SYM_FUNC
} SymbolKind;

typedef struct {
    CType type;
    int is_array;
} ParamSig;

typedef struct Symbol {
    char* name;
    SymbolKind kind;
    CType type;
    int line;
    int depth;

    int array_size;

    ParamSig* params;
    int param_count;

    struct Symbol* next_in_scope;
    struct Symbol* next_all;
} Symbol;

typedef struct Scope {
    Symbol* symbols;
    struct Scope* parent;
    int depth;
} Scope;

typedef struct {
    Scope* top;
    Symbol* all;
} Symtab;

/**
 * Inicializa a tabela de símbolos e cria o escopo global.
 */
void symtab_init(Symtab* st);

/**
 * Libera todos os símbolos e escopos associados à tabela.
 */
void symtab_free(Symtab* st);

/**
 * Entra em um novo escopo (empilha um frame).
 */
void symtab_enter_scope(Symtab* st);

/**
 * Sai do escopo atual (desempilha um frame).
 */
void symtab_exit_scope(Symtab* st);

/**
 * Procura um símbolo em todos os escopos visíveis (do mais interno ao global).
 */
const Symbol* symtab_lookup(const Symtab* st, const char* name);

/**
 * Procura um símbolo apenas no escopo atual.
 */
const Symbol* symtab_lookup_current(const Symtab* st, const char* name);

/**
 * Declara uma variável escalar no escopo atual.
 */
int symtab_declare_var(Symtab* st, const char* name, CType type, int line);

/**
 * Declara um array no escopo atual, com tamanho (quando conhecido).
 */
int symtab_declare_array(Symtab* st, const char* name, CType type, int array_size, int line);

/**
 * Declara uma função no escopo atual, copiando a assinatura de parâmetros.
 */
int symtab_declare_func(Symtab* st, const char* name, CType ret_type, const ParamSig* params, int param_count, int line);

/**
 * Verifica se o nome é reservado para funções builtin.
 */
int symtab_is_builtin_name(const char* name);

/**
 * Define as funções builtin na tabela de símbolos.
 */
void symtab_define_builtins(Symtab* st);

#endif


