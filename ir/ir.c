#include "ir.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Cria uma cópia da string s no heap.
 */
static char* xstrdup(const char* s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char* r = (char*)malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n + 1);
    return r;
}

/**
 * Inicializa a struct do IR.
 */
void ir_init(IRProgram* p) {
    p->items = NULL;
    p->len = 0;
    p->cap = 0;
    p->temp_counter = 0;
    p->label_counter = 0;
}

/**
 * Libera a struct do IR.
 */
void ir_free(IRProgram* p) {
    if (!p) return;
    for (size_t i = 0; i < p->len; i++) {
        free(p->items[i].op);
        free(p->items[i].arg1);
        free(p->items[i].arg2);
        free(p->items[i].res);
    }
    free(p->items);
    p->items = NULL;
    p->len = 0;
    p->cap = 0;
}

/**
 * Garante capacidade mínima no vetor de quadruplas.
 */
static void ensure_cap(IRProgram* p, size_t need) {
    if (p->cap >= need) return;
    size_t nc = p->cap ? p->cap * 2 : 64;
    while (nc < need) nc *= 2;
    Quad* ni = (Quad*)realloc(p->items, nc * sizeof(Quad));
    if (!ni) abort();
    p->items = ni;
    p->cap = nc;
}

/**
 * Cria nomes temporários únicos com base no contador do IR.
 */
char* ir_new_temp(IRProgram* p) {
    char buf[64];
    p->temp_counter++;
    snprintf(buf, sizeof(buf), "t%d", p->temp_counter);
    return xstrdup(buf);
}

/**
 * Cria nomes de label únicos com base no contador do IR.
 */
char* ir_new_label(IRProgram* p) {
    char buf[64];
    p->label_counter++;
    snprintf(buf, sizeof(buf), "L%d", p->label_counter);
    return xstrdup(buf);
}

/**
 * Emite uma quadrupla no programa IR.
 */
void ir_emit(IRProgram* p, const char* op, const char* arg1, const char* arg2, const char* res) {
    ensure_cap(p, p->len + 1);
    Quad q;
    q.op = xstrdup(op ? op : "-");
    q.arg1 = xstrdup(arg1 ? arg1 : "-");
    q.arg2 = xstrdup(arg2 ? arg2 : "-");
    q.res = xstrdup(res ? res : "-");
    p->items[p->len++] = q;
}

/**
 * Escreve o IR em formato de quadruplas para um descritor de arquivo.
 */
static void ir_write_fp(const IRProgram* p, FILE* f) {
    for (size_t i = 0; i < p->len; i++) {
        const Quad* q = &p->items[i];
        fprintf(f, "(%s, %s, %s, %s)\n",
                q->op ? q->op : "-",
                q->arg1 ? q->arg1 : "-",
                q->arg2 ? q->arg2 : "-",
                q->res ? q->res : "-");
    }
}

/**
 * Serializa o IR para um arquivo no caminho especificado.
 */
int ir_write_file(const IRProgram* p, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return 0;
    ir_write_fp(p, f);
    fclose(f);
    return 1;
}

/**
 * Serializa o IR para um descritor de arquivo.
 */
void ir_write_stream(const IRProgram* p, void* file_ptr) {
    ir_write_fp(p, (FILE*)file_ptr);
}



