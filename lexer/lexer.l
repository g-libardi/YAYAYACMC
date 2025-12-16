%option noyywrap
%option yylineno

%{
    #include "../parser/parser.tab.h"
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdbool.h>
    #include <unistd.h>

    extern int lexer_emit_tokens;

    static const char* token_name(int tok) {
        switch (tok) {
            case ELSE: return "ELSE";
            case IF: return "IF";
            case INT: return "INT";
            case RETURN: return "RETURN";
            case VOID: return "VOID";
            case WHILE: return "WHILE";

            case PLUS: return "PLUS";
            case MINUS: return "MINUS";
            case MULTIPLY: return "MULTIPLY";
            case DIVIDE: return "DIVIDE";

            case LESS_THAN: return "LESS_THAN";
            case LESS_THAN_OR_EQUAL: return "LESS_THAN_OR_EQUAL";
            case GREATER_THAN: return "GREATER_THAN";
            case GREATER_THAN_OR_EQUAL: return "GREATER_THAN_OR_EQUAL";
            case EQUAL: return "EQUAL";
            case NOT_EQUAL: return "NOT_EQUAL";

            case ASSIGN: return "ASSIGN";

            case SEMICOLON: return "SEMICOLON";
            case COMMA: return "COMMA";
            case LEFT_PAREN: return "LEFT_PAREN";
            case RIGHT_PAREN: return "RIGHT_PAREN";
            case LEFT_BRACKET: return "LEFT_BRACKET";
            case RIGHT_BRACKET: return "RIGHT_BRACKET";
            case LEFT_BRACE: return "LEFT_BRACE";
            case RIGHT_BRACE: return "RIGHT_BRACE";

            case ID: return "ID";
            case NUM: return "NUM";
            default: return "UNKNOWN";
        }
    }

    static void print_escaped_lexeme(FILE* out, const char* s) {
        for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
            switch (*p) {
                case '\n': fputs("\\n", out); break;
                case '\t': fputs("\\t", out); break;
                case '\r': fputs("\\r", out); break;
                case '\\': fputs("\\\\", out); break;
                case '\'': fputs("\\'", out); break;
                default:
                    if (*p < 32) {
                        fprintf(out, "\\x%02x", (unsigned)*p);
                    } else {
                        fputc(*p, out);
                    }
                    break;
            }
        }
    }

    static void emit_token(int tok) {
        if (!lexer_emit_tokens) {
            return;
        }
        printf("%d %s ('", yylineno, token_name(tok));
        print_escaped_lexeme(stdout, yytext);
        puts("')");
    }
%}

letters     [a-zA-Z]
digits      [0-9]
whitespace  [ \t\n]

/*
 * C- Language
 * - Keywords: else, if, int, return, void, while
 * - Math operators: +, -, *, /
 * - Comparison operators: <, <=, >, >=, ==, !=
 * - Assignment operator: =
 * - Delimiters: ; , ( ) [ ] { }
 * - Comment delimiters: slash-star, star-slash
 * - Identifiers, numbers; whitespace/comments are ignored
 */

%x COMMENT

%%
"else"   { emit_token(ELSE); return ELSE; }
"if"     { emit_token(IF); return IF; }
"int"    { emit_token(INT); return INT; }
"return" { emit_token(RETURN); return RETURN; }
"void"   { emit_token(VOID); return VOID; }
"while"  { emit_token(WHILE); return WHILE; }

"+" { emit_token(PLUS); return PLUS; }
"-" { emit_token(MINUS); return MINUS; }
"*" { emit_token(MULTIPLY); return MULTIPLY; }
"/" { emit_token(DIVIDE); return DIVIDE; }

"<=" { emit_token(LESS_THAN_OR_EQUAL); return LESS_THAN_OR_EQUAL; }
"<"  { emit_token(LESS_THAN); return LESS_THAN; }
">=" { emit_token(GREATER_THAN_OR_EQUAL); return GREATER_THAN_OR_EQUAL; }
">"  { emit_token(GREATER_THAN); return GREATER_THAN; }
"==" { emit_token(EQUAL); return EQUAL; }
"!=" { emit_token(NOT_EQUAL); return NOT_EQUAL; }

"=" { emit_token(ASSIGN); return ASSIGN; }

";" { emit_token(SEMICOLON); return SEMICOLON; }
"," { emit_token(COMMA); return COMMA; }
"(" { emit_token(LEFT_PAREN); return LEFT_PAREN; }
")" { emit_token(RIGHT_PAREN); return RIGHT_PAREN; }
"[" { emit_token(LEFT_BRACKET); return LEFT_BRACKET; }
"]" { emit_token(RIGHT_BRACKET); return RIGHT_BRACKET; }
"{" { emit_token(LEFT_BRACE); return LEFT_BRACE; }
"}" { emit_token(RIGHT_BRACE); return RIGHT_BRACE; }

 "/*" { BEGIN(COMMENT); }

<COMMENT>"*/" { BEGIN(INITIAL); }
<COMMENT>"/*" {
    fprintf(stderr, "ERRO LEXICO: ('");
    print_escaped_lexeme(stderr, yytext);
    fprintf(stderr, "') - LINHA: %d\n", yylineno);
    exit(1);
}
<COMMENT>\n { /* yylineno handled by flex */ }
<COMMENT>.  { /* consume comment content */ }
<COMMENT><<EOF>> {
    fprintf(stderr, "ERRO LEXICO: ('EOF') - LINHA: %d\n", yylineno);
    exit(1);
}

({letters}|_)(({letters}|{digits}|_))* {
    yylval.str = strdup(yytext);
    emit_token(ID);
    return ID;
}

{digits}+ {
    yylval.str = strdup(yytext);
    emit_token(NUM);
    return NUM;
}

{whitespace}+ { /* ignore whitespace */ }

<<EOF>> { return 0; }

. {
    fprintf(stderr, "ERRO LEXICO: ('");
    print_escaped_lexeme(stderr, yytext);
    fprintf(stderr, "') - LINHA: %d\n", yylineno);
    exit(1);
}
%%
