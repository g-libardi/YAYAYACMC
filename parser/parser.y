%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ast/ast.h"

extern int yylineno;
extern int yylex(void);
extern char* yytext;

int parser_error_count = 0;
ASTNode* parser_ast_root = NULL;

static void yyerror(const char* msg);

/**
 * Converte o nome do token para um lexema.
 */
static const char* token_name_to_lexeme(const char* name) {
    if (!name) return "token";

    /* Palavras reservadas */
    if (strcmp(name, "IF") == 0) return "if";
    if (strcmp(name, "ELSE") == 0) return "else";
    if (strcmp(name, "INT") == 0) return "int";
    if (strcmp(name, "VOID") == 0) return "void";
    if (strcmp(name, "WHILE") == 0) return "while";
    if (strcmp(name, "RETURN") == 0) return "return";

    /* Delimitadores */
    if (strcmp(name, "LEFT_PAREN") == 0) return "(";
    if (strcmp(name, "RIGHT_PAREN") == 0) return ")";
    if (strcmp(name, "LEFT_BRACE") == 0) return "{";
    if (strcmp(name, "RIGHT_BRACE") == 0) return "}";
    if (strcmp(name, "LEFT_BRACKET") == 0) return "[";
    if (strcmp(name, "RIGHT_BRACKET") == 0) return "]";
    if (strcmp(name, "SEMICOLON") == 0) return ";";
    if (strcmp(name, "COMMA") == 0) return ",";

    /* Operadores */
    if (strcmp(name, "PLUS") == 0) return "+";
    if (strcmp(name, "MINUS") == 0) return "-";
    if (strcmp(name, "MULTIPLY") == 0) return "*";
    if (strcmp(name, "DIVIDE") == 0) return "/";
    if (strcmp(name, "ASSIGN") == 0) return "=";
    if (strcmp(name, "LESS_THAN") == 0) return "<";
    if (strcmp(name, "LESS_THAN_OR_EQUAL") == 0) return "<=";
    if (strcmp(name, "GREATER_THAN") == 0) return ">";
    if (strcmp(name, "GREATER_THAN_OR_EQUAL") == 0) return ">=";
    if (strcmp(name, "EQUAL") == 0) return "==";
    if (strcmp(name, "NOT_EQUAL") == 0) return "!=";

    /* Identificadores */
    if (strcmp(name, "ID") == 0) return "ID";

    /* Números */
    if (strcmp(name, "NUM") == 0) return "NUM";

    return name;
}
%}

%define parse.error verbose

%code requires {
    typedef struct ASTNode ASTNode;
}

%union {
    char* str;
    ASTNode* node;
    int ival;
}

%token ELSE IF INT RETURN VOID WHILE
%token PLUS MINUS MULTIPLY DIVIDE
%token LESS_THAN LESS_THAN_OR_EQUAL GREATER_THAN GREATER_THAN_OR_EQUAL EQUAL NOT_EQUAL
%token ASSIGN
%token SEMICOLON COMMA LEFT_PAREN RIGHT_PAREN LEFT_BRACKET RIGHT_BRACKET LEFT_BRACE RIGHT_BRACE
%token <str> ID NUM

%type <node> program declaration_list declaration var_declaration fun_declaration params param_list param
%type <node> compound_stmt local_declarations statement_list statement expression_stmt selection_stmt iteration_stmt return_stmt
%type <node> expression var simple_expression additive_expression term factor call args arg_list
%type <ival> type_specifier relop addop mulop

%%

program
  : declaration_list
    {
        parser_ast_root = ast_new(AST_PROGRAM, yylineno);
        if (parser_ast_root) parser_ast_root->left = $1;
        $$ = parser_ast_root;
    }
  ;

declaration_list
  : declaration_list declaration { $$ = ast_list_append($1, $2); }
  | declaration { $$ = $1; }
  ;

declaration
  : var_declaration { $$ = $1; }
  | fun_declaration { $$ = $1; }
  ;

var_declaration
  : type_specifier ID SEMICOLON
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $2; }
        ASTNode* n = ast_new(AST_VAR_DECL, yylineno);
        if (n) { n->ctype = (CType)$1; n->left = idn; }
        $$ = n;
    }
  | type_specifier ID LEFT_BRACKET NUM RIGHT_BRACKET SEMICOLON
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $2; }
        ASTNode* size = ast_new(AST_NUM, yylineno);
        if (size) { size->text = $4; }
        ASTNode* n = ast_new(AST_VAR_DECL, yylineno);
        if (n) { n->ctype = (CType)$1; n->left = idn; n->right = size; }
        $$ = n;
    }
  ;

type_specifier
  : INT { $$ = TYPE_INT; }
  | VOID { $$ = TYPE_VOID; }
  ;

fun_declaration
  : type_specifier ID LEFT_PAREN params RIGHT_PAREN compound_stmt
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $2; }
        ASTNode* n = ast_new(AST_FUN_DECL, yylineno);
        if (n) { n->ctype = (CType)$1; n->left = idn; n->right = $4; idn->next = $6; }
        $$ = n;
    }
  ;

params
  : param_list { $$ = $1; }
  | VOID { $$ = NULL; }
  ;

param_list
  : param_list COMMA param { $$ = ast_list_append($1, $3); }
  | param { $$ = $1; }
  ;

param
  : type_specifier ID
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $2; }
        ASTNode* n = ast_new(AST_PARAM, yylineno);
        if (n) { n->ctype = (CType)$1; n->left = idn; }
        $$ = n;
    }
  | type_specifier ID LEFT_BRACKET RIGHT_BRACKET
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $2; }
        ASTNode* n = ast_new(AST_PARAM, yylineno);
        if (n) { n->ctype = (CType)$1; n->left = idn; n->right = ast_new(AST_VAR, yylineno); }
        $$ = n;
    }
  ;

compound_stmt
  : LEFT_BRACE local_declarations statement_list RIGHT_BRACE
    {
        ASTNode* n = ast_new(AST_COMPOUND_STMT, yylineno);
        if (n) { n->left = $2; n->right = $3; }
        $$ = n;
    }
  ;

local_declarations
  : local_declarations var_declaration { $$ = ast_list_append($1, $2); }
  | /* empty */ { $$ = NULL; }
  ;

statement_list
  : statement_list statement { $$ = ast_list_append($1, $2); }
  | /* empty */ { $$ = NULL; }
  ;

statement
  : expression_stmt { $$ = $1; }
  | compound_stmt { $$ = $1; }
  | selection_stmt { $$ = $1; }
  | iteration_stmt { $$ = $1; }
  | return_stmt { $$ = $1; }
  | error RIGHT_BRACE { yyerrok; $$ = NULL; }
  ;

expression_stmt
  : expression SEMICOLON
    {
        ASTNode* n = ast_new(AST_EXPR_STMT, yylineno);
        if (n) n->left = $1;
        $$ = n;
    }
  | SEMICOLON { $$ = ast_new(AST_EXPR_STMT, yylineno); }
  | error SEMICOLON { yyerrok; $$ = NULL; }
  ;

selection_stmt
  : IF LEFT_PAREN expression RIGHT_PAREN statement
    {
        ASTNode* n = ast_new(AST_SELECTION_STMT, yylineno);
        if (n) { n->left = $3; n->right = $5; }
        $$ = n;
    }
  | IF LEFT_PAREN expression RIGHT_PAREN statement ELSE statement
    {
        ASTNode* n = ast_new(AST_SELECTION_STMT, yylineno);
        if (n) {
            n->left = $3;
            n->right = $5;
            if ($5) {
                $5->next = $7;
            } else {
                n->right = $7;
            }
        }
        $$ = n;
    }
  ;

iteration_stmt
  : WHILE LEFT_PAREN expression RIGHT_PAREN statement
    {
        ASTNode* n = ast_new(AST_ITERATION_STMT, yylineno);
        if (n) { n->left = $3; n->right = $5; }
        $$ = n;
    }
  ;

return_stmt
  : RETURN SEMICOLON
    { $$ = ast_new(AST_RETURN_STMT, yylineno); }
  | RETURN expression SEMICOLON
    {
        ASTNode* n = ast_new(AST_RETURN_STMT, yylineno);
        if (n) n->left = $2;
        $$ = n;
    }
  ;

expression
  : var ASSIGN expression
    {
        ASTNode* n = ast_new(AST_ASSIGN_EXPR, yylineno);
        if (n) { n->left = $1; n->right = $3; n->text = strdup("="); }
        $$ = n;
    }
  | simple_expression { $$ = $1; }
  ;

var
  : ID
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $1; }
        ASTNode* n = ast_new(AST_VAR, yylineno);
        if (n) n->left = idn;
        $$ = n;
    }
  | ID LEFT_BRACKET expression RIGHT_BRACKET
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) { idn->text = $1; }
        ASTNode* n = ast_new(AST_VAR, yylineno);
        if (n) { n->left = idn; n->right = $3; }
        $$ = n;
    }
  ;

simple_expression
  : additive_expression relop additive_expression
    {
        ASTNode* n = ast_new(AST_SIMPLE_EXPR, yylineno);
        if (n) { n->left = $1; n->right = $3; n->text = strdup(token_name_to_lexeme($2 == LESS_THAN ? "LESS_THAN" :
                                                                       $2 == LESS_THAN_OR_EQUAL ? "LESS_THAN_OR_EQUAL" :
                                                                       $2 == GREATER_THAN ? "GREATER_THAN" :
                                                                       $2 == GREATER_THAN_OR_EQUAL ? "GREATER_THAN_OR_EQUAL" :
                                                                       $2 == EQUAL ? "EQUAL" : "NOT_EQUAL")); }
        $$ = n;
    }
  | additive_expression { $$ = $1; }
  ;

relop
  : LESS_THAN_OR_EQUAL { $$ = LESS_THAN_OR_EQUAL; }
  | LESS_THAN { $$ = LESS_THAN; }
  | GREATER_THAN { $$ = GREATER_THAN; }
  | GREATER_THAN_OR_EQUAL { $$ = GREATER_THAN_OR_EQUAL; }
  | EQUAL { $$ = EQUAL; }
  | NOT_EQUAL { $$ = NOT_EQUAL; }
  ;

additive_expression
  : additive_expression addop term
    {
        ASTNode* n = ast_new(AST_ADD_EXPR, yylineno);
        if (n) { n->left = $1; n->right = $3; n->text = strdup($2 == PLUS ? "+" : "-"); }
        $$ = n;
    }
  | term { $$ = $1; }
  ;

addop
  : PLUS { $$ = PLUS; }
  | MINUS { $$ = MINUS; }
  ;

term
  : term mulop factor
    {
        ASTNode* n = ast_new(AST_TERM, yylineno);
        if (n) { n->left = $1; n->right = $3; n->text = strdup($2 == MULTIPLY ? "*" : "/"); }
        $$ = n;
    }
  | factor { $$ = $1; }
  ;

mulop
  : MULTIPLY { $$ = MULTIPLY; }
  | DIVIDE { $$ = DIVIDE; }
  ;

factor
  : LEFT_PAREN expression RIGHT_PAREN { $$ = $2; }
  | var { $$ = $1; }
  | call { $$ = $1; }
  | NUM
    {
        ASTNode* n = ast_new(AST_NUM, yylineno);
        if (n) n->text = $1;
        $$ = n;
    }
  ;

call
  : ID LEFT_PAREN args RIGHT_PAREN
    {
        ASTNode* idn = ast_new(AST_ID, yylineno);
        if (idn) idn->text = $1;
        ASTNode* n = ast_new(AST_CALL, yylineno);
        if (n) { n->left = idn; n->right = $3; }
        $$ = n;
    }
  ;

args
  : arg_list { $$ = $1; }
  | /* empty */ { $$ = NULL; }
  ;

arg_list
  : arg_list COMMA expression { $$ = ast_list_append($1, $3); }
  | expression { $$ = $1; }
  ;

%%

/**
 * Handler de erro sintático do Bison.
 */
static void yyerror(const char* msg) {
    const char* unexpected = "token";
    const char* expected = "token";
    const char* unexpected_lexeme = "token";
    const char* expected_lexeme = "token";

    if (msg) {
        if (strstr(msg, "end of file")) {
            unexpected = "EOF";
        }

        const char* u = strstr(msg, "unexpected ");
        if (u) {
            u += strlen("unexpected ");
            const char* end = strchr(u, ',');
            unexpected = u;
            if (end) {
                static char ubuf[128];
                size_t n = (size_t)(end - u);
                if (n >= sizeof(ubuf)) n = sizeof(ubuf) - 1;
                memcpy(ubuf, u, n);
                ubuf[n] = '\0';
                unexpected = ubuf;
            }
        }

        const char* e = strstr(msg, "expecting ");
        if (e) {
            e += strlen("expecting ");
            const char* end = strstr(e, " or ");
            if (!end) end = strchr(e, ',');
            expected = e;
            if (end) {
                static char ebuf[128];
                size_t n = (size_t)(end - e);
                if (n >= sizeof(ebuf)) n = sizeof(ebuf) - 1;
                memcpy(ebuf, e, n);
                ebuf[n] = '\0';
                expected = ebuf;
            }
        }
    }

    if (strcmp(unexpected, "ID") == 0 || strcmp(unexpected, "NUM") == 0) {
        unexpected_lexeme = (yytext && yytext[0]) ? yytext : token_name_to_lexeme(unexpected);
    } else if (strcmp(unexpected, "EOF") == 0) {
        unexpected_lexeme = "EOF";
    } else {
        unexpected_lexeme = token_name_to_lexeme(unexpected);
    }

    expected_lexeme = token_name_to_lexeme(expected);

    parser_error_count++;
    fprintf(stderr,
            "ERRO SINTATICO: token inesperado ''%s'', esperado ''%s'' - LINHA: %d\n",
            unexpected_lexeme,
            expected_lexeme,
            yylineno);
}


