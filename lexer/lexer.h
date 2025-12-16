#ifndef LEXER_H
#define LEXER_H

typedef enum {
    // Keywords
    ELSE = 256,
    IF,
    INT,
    RETURN,
    VOID,
    WHILE,
    
    // Operators
    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    LESS_THAN,
    LESS_THAN_OR_EQUAL,
    GREATER_THAN,
    GREATER_THAN_OR_EQUAL,
    EQUAL,
    NOT_EQUAL,
    ASSIGN,
    
    // Delimiters
    SEMICOLON,
    COMMA,
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_BRACE,
    RIGHT_BRACE,
    
    // Comments
    COMMENT_START,
    COMMENT_END,
    
    // Identifiers and literals
    ID,
    NUM,
    
    // Whitespace
    WS,
    
    // End of file
    EOF_TOKEN = 0
} TokenType;

#endif
