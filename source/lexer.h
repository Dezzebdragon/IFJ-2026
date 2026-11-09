#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    STATE_DEFAULT,
    STATE_EQL,
    STATE_AND,
    STATE_OR,
    STATE_L_PARENTH,
    STATE_QUOTE,
    STATE_ESCAPE,
    STATE_INSIDE_STRING,
    STATE_QUOTE_2,
    STATE_MULTILINE_STRING,
    STATE_MULTILINE_STRING_END_1,
    STATE_MULTILINE_STRING_END_2,
    STATE_LESS,
    STATE_GREATER,
    STATE_NOT,
    STATE_PLUS,
    STATE_DIVIDE,
    STATE_INSIDE_LINE_COMMENT,
    STATE_INSIDE_BLOCK_COMMENT,
    STATE_INSIDE_ID,
    STATE_INSIDE_ATMAIN, // in the middle of reading @main
    STATE_BLOCK_COMMENT_SLASH, // '/' inside block comment -- possible nested '/*'
    STATE_BLOCK_COMMENT_STAR, // '*' inside block comment -- possible '*/'
    STATE_AFTER_BLOCK_COMMENT, // after multiline block comment -- only whitespace until '\n'
    STATE_ZERO,
    STATE_INT,
    STATE_INT_US,
    STATE_FRACT,
    STATE_FRACT_US,
    STATE_EXP,
    STATE_EXP_US,
    STATE_EXP_SIGN,
    STATE_DOT,

} state_t; // mealy finite state machine

typedef enum {
    TOK_ERROR,
    TOK_EOF,
    TOK_EOL, // '\n'
    TOK_L_PARENTH, // '('
    TOK_R_PARENTH, // ')'
    TOK_L_BRACKET, // '['
    TOK_R_BRACKET, // ']'
    TOK_ASSIGN, // '='
    TOK_EQUALS, // '=='
    TOK_COLON, // ':'
    TOK_SEMICOLON, // ';'
    //TOK_AND_1, // '&'
    TOK_AND, // '&&'
    TOK_OR_1, // '|'
    TOK_OR_2, // '||'
    TOK_STAR, // '*'
    TOK_UNIT, // '()'
    TOK_LESS, // '<'
    TOK_GREATER, // '>'
    TOK_LESS_EQ, // '<='
    TOK_GREATER_EQ, // '>='
    TOK_NOT, // '!'
    TOK_NOT_EQ, // '!='
    TOK_LEFT_ARROW, // '<-'
    TOK_PLUS, // '+'
    TOK_CONCAT, // '++'
    TOK_MINUS, // '-'
    TOK_DIV, // '/'
    TOK_UNDERSCORE, // '_'
    TOK_COMMA, // ','
    TOK_ATMAIN, // '@main'
    TOK_RIGHT_FAT__ARROW, // '=>'
    TOK_DOT, // '.'
    TOK_BOOL, // true, false
    TOK_DOT_STAR, // '.*' (import ifj26.*)
    

    TOK_ID, // my_variable
    TOK_STRING_LIT, // "ahoj\n"
    TOK_KEYWORD, // "if"

    TOK_INT_LIT, // 123
    TOK_DOUBLE_LIT, // 123e-45
    
} tok_name_t;

typedef enum {
    DEF,
    DO, 
    DOUBLE,
    ELSE,
    IF,
    IMPORT,
    INT,
    RETURN,
    STRING,
    THEN,
    UNIT,
    VAL,
    VAR,
    WHILE,
    BOOLEAN,
    CASE,
    CLASS,
    EXTENSION,
    FOR,
    LIST,
    MATCH,
    TYPE,
} keyword_t;

typedef struct {
    char *data;
    size_t length;
    size_t allocated;
} string_t;

typedef union {
    int i;
    double d;
    string_t s;
    keyword_t k;
} token_value_t;

typedef struct {
    tok_name_t name;
    token_value_t value;
    unsigned line;
    unsigned column;
    unsigned block;
} token_t;


token_t get_token(void);
void init_token(token_t *token);
void delete_token(token_t *token);
void str_init(string_t *str);
void char_push(string_t *str, char c);
extern const char *const tok_names[];

#endif
