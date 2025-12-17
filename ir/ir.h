#ifndef IR_H
#define IR_H

#include <stddef.h>

typedef struct {
    char* op;
    char* arg1;
    char* arg2;
    char* res;
} Quad;

typedef struct {
    Quad* items;
    size_t len;
    size_t cap;
    int temp_counter;
    int label_counter;
} IRProgram;

void ir_init(IRProgram* p);

void ir_free(IRProgram* p);

char* ir_new_temp(IRProgram* p);

char* ir_new_label(IRProgram* p);

void ir_emit(IRProgram* p, const char* op, const char* arg1, const char* arg2, const char* res);

int ir_write_file(const IRProgram* p, const char* path);

void ir_write_stream(const IRProgram* p, void* file_ptr);

#endif



