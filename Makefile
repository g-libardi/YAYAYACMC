CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L
TARGET = yayayacmc
SRCDIR = .
LEXERDIR = lexer
PARSERDIR = parser
TOOLSDIR = tools

LEX_SRC = $(LEXERDIR)/lexer.l
LEX_GEN = $(LEXERDIR)/lex.yy.c
YACC_SRC = $(PARSERDIR)/parser.y
YACC_GEN_C = $(PARSERDIR)/parser.tab.c
YACC_GEN_H = $(PARSERDIR)/parser.tab.h

SOURCES = main.c \
          $(LEX_GEN) \
          $(YACC_GEN_C) \
          ast/ast.c \
          ast/ast_dot.c \
          symtab/symtab.c \
          symtab/symtab_dump.c \
          ir/ir.c \
          ir/ir_gen.c \
          semantic/semantic.c

OBJECTS = $(SOURCES:.c=.o)

LEXDUMP_SOURCES = $(TOOLSDIR)/lexdump.c \
                  $(LEX_GEN) \
                  $(YACC_GEN_C) \
                  ast/ast.c \
                  ast/ast_dot.c \
                  symtab/symtab.c \
                  symtab/symtab_dump.c \
                  ir/ir.c \
                  ir/ir_gen.c \
                  semantic/semantic.c
LEXDUMP_OBJECTS = $(LEXDUMP_SOURCES:.c=.o)
LEXDUMP_BIN = lexdump

.PHONY: all clean

all: $(TARGET) $(LEXDUMP_BIN)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)

$(LEXDUMP_BIN): $(LEXDUMP_OBJECTS)
	$(CC) $(CFLAGS) -o $(LEXDUMP_BIN) $(LEXDUMP_OBJECTS)

$(YACC_GEN_C) $(YACC_GEN_H): $(YACC_SRC)
	bison -d -o $(YACC_GEN_C) $(YACC_SRC)

$(LEX_GEN): $(LEX_SRC) $(YACC_GEN_H)
	flex -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(LEXDUMP_OBJECTS) $(TARGET) $(LEXDUMP_BIN) $(LEX_GEN) $(YACC_GEN_C) $(YACC_GEN_H)

