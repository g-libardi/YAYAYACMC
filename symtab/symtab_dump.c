#include "symtab_dump.h"
#include <string.h>

static const char* kind_name(SymbolKind k) {
    switch (k) {
        case SYM_VAR: return "VAR";
        case SYM_ARRAY: return "ARRAY";
        case SYM_FUNC: return "FUNC";
        default: return "SYM";
    }
}

static const char* type_name(CType t) {
    return t == TYPE_VOID ? "void" : "int";
}

void symtab_dump(FILE* out, const Symtab* st) {
    if (!out || !st) return;
    fprintf(out, "name\tkind\ttype\tdepth\tline\textra\n");
    for (const Symbol* s = st->all; s; s = s->next_all) {
        fprintf(out, "%s\t%s\t%s\t%d\t%d\t", s->name, kind_name(s->kind), type_name(s->type), s->depth, s->line);
        if (s->kind == SYM_ARRAY) {
            fprintf(out, "size=%d", s->array_size);
        } else if (s->kind == SYM_FUNC) {
            fprintf(out, "params=%d", s->param_count);
        } else {
            fputs("-", out);
        }
        if (symtab_is_builtin_name(s->name)) {
            fprintf(out, "\tbuiltin");
        }
        fputc('\n', out);
    }
}



