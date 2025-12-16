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

void symtab_init(Symtab* st);
void symtab_free(Symtab* st);

void symtab_enter_scope(Symtab* st);
void symtab_exit_scope(Symtab* st);

const Symbol* symtab_lookup(const Symtab* st, const char* name);
const Symbol* symtab_lookup_current(const Symtab* st, const char* name);

int symtab_declare_var(Symtab* st, const char* name, CType type, int line);
int symtab_declare_array(Symtab* st, const char* name, CType type, int array_size, int line);
int symtab_declare_func(Symtab* st, const char* name, CType ret_type, const ParamSig* params, int param_count, int line);

int symtab_is_builtin_name(const char* name);
void symtab_define_builtins(Symtab* st);

#endif


