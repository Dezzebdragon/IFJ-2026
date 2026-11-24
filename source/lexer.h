/**
 * @file lexer.h
 * @brief Lexical analyzer interface for the IFJ26 compiler.
 *
 *
 * Reads IFJ26 source from stdin and returns one token per get_token() call.
 * Block structure is reported as TOK_INDENT / TOK_DEDENT tokens produced
 * from a stack of open indentation widths.
 */



#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

/** @brief States of the lexer's finite automaton (Mealy machine). */
typedef enum {
    STATE_DEFAULT,                  ///< outside any token, also handles line-start indentation
    STATE_EQL,                      ///< after '=' ('=', '==' or '=>')
    STATE_AND,                      ///< after '&', expects a second '&'
    STATE_OR,                       ///< after '|' ('|' or '||')
    STATE_QUOTE,                    ///< after the opening '"'
    STATE_ESCAPE,                   ///< after '\' inside a string literal
    STATE_INSIDE_STRING,            ///< inside a one-line string literal
    STATE_QUOTE_2,                  ///< after '""' (empty string or start of a multiline string)
    STATE_MULTILINE_STRING,         ///< inside a """ string
    STATE_MULTILINE_STRING_END_1,   ///< one '"' seen inside a multiline string
    STATE_MULTILINE_STRING_END_2,   ///< two '"' seen inside a multiline string
    STATE_LESS,                     ///< after '<' ('<', '<=' or '<-')
    STATE_GREATER,                  ///< after '>' ('>' or '>=')
    STATE_NOT,                      ///< after '!' ('!' or '!=')
    STATE_PLUS,                     ///< after '+' ('+' or '++')
    STATE_DIVIDE,                   ///< after '/' (division, line comment or block comment)
    STATE_INSIDE_LINE_COMMENT,      ///< inside a '//' comment
    STATE_INSIDE_BLOCK_COMMENT,     ///< inside a '/* */' comment
    STATE_INSIDE_ID,                ///< inside an identifier, keyword or boolean literal
    STATE_INSIDE_ATMAIN,            ///< in the middle of reading @main
    STATE_BLOCK_COMMENT_SLASH,      ///< '/' inside block comment -- possible nested '/*'
    STATE_BLOCK_COMMENT_STAR,       ///< '*' inside block comment -- possible '*/'
    STATE_AFTER_BLOCK_COMMENT,      ///< after multiline block comment -- only whitespace until '\n'
    STATE_ZERO,                     ///< after a leading '0'
    STATE_INT,                      ///< inside an integer literal
    STATE_INT_US,                   ///< '_' inside the integer part, a digit must follow
    STATE_FRACT,                    ///< inside the fractional part
    STATE_FRACT_US,                 ///< '_' inside the fractional part, a digit must follow
    STATE_EXP,                      ///< inside the exponent digits
    STATE_EXP_US,                   ///< '_' inside the exponent, a digit must follow
    STATE_EXP_SIGN,                 ///< after 'e' / 'E', optional sign and a digit must follow
    STATE_DOT,                      ///< after '.' ('.', '.*' or start of a double like .5)

} state_t;

/** @brief Token types returned by get_token(). */
typedef enum {
    TOK_ERROR,              ///< lexical error (exit code 1), the message is already on stderr
    TOK_EOF,                ///< end of input, sent after all pending TOK_DEDENT
    TOK_EOL,                ///< end of a logical line ('\n')
    TOK_INDENT,             ///< a new block opened (one per block, whatever its width)
    TOK_DEDENT,             ///< a block closed (one per closed block)
    TOK_L_PARENTH,          ///< '('
    TOK_R_PARENTH,          ///< ')'
    TOK_L_BRACKET,          ///< '['
    TOK_R_BRACKET,          ///< ']'
    TOK_ASSIGN,             ///< '='
    TOK_EQUALS,             ///< '=='
    TOK_COLON,              ///< ':'
    TOK_SEMICOLON,          ///< ';'
    //TOK_AND_1, // '&'
    TOK_AND,                ///< '&&'
    TOK_OR_1,               ///< '|'
    TOK_OR_2,               ///< '||'
    TOK_STAR,               ///< '*'
    TOK_LESS,               ///< '<'
    TOK_GREATER,            ///< '>'
    TOK_LESS_EQ,            ///< '<='
    TOK_GREATER_EQ,         ///< '>='
    TOK_NOT,                ///< '!'
    TOK_NOT_EQ,             ///< '!='
    TOK_LEFT_ARROW,         ///< '<-'
    TOK_PLUS,               ///< '+'
    TOK_CONCAT,             ///< '++'
    TOK_MINUS,              ///< '-'
    TOK_DIV,                ///< '/'
    TOK_UNDERSCORE,         ///< '_'
    TOK_COMMA,              ///< ','
    TOK_ATMAIN,             ///< '@main'
    TOK_RIGHT_FAT__ARROW,   ///< '=>'
    TOK_DOT,                ///< '.'
    TOK_BOOL,               ///< true / false, stored in value.i (1 or 0)
    TOK_DOT_STAR,           ///< '.*' (import ifj26.*)
    TOK_ID,                 ///< identifier, text in value.s (e.g. my_variable)
    TOK_STRING_LIT,         ///< string literal, decoded text in value.s (e.g. "ahoj\n")
    TOK_KEYWORD,            ///< keyword, which one is in value.k (e.g. "if")
    TOK_INT_LIT,            ///< integer literal, stored in value.i (e.g. 123)
    TOK_DOUBLE_LIT,         ///< double literal, stored in value.d (e.g. 123e-45)

} tok_name_t;

/** @brief Reserved words; stored in token_value_t::k for TOK_KEYWORD. */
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

/** @brief Growable, NUL-terminated string. */
typedef struct {
    char *data;         ///< heap buffer, NULL when unused
    size_t length;      ///< characters stored, without the terminating '\0'
    size_t allocated;   ///< allocated size of data in bytes
} string_t;

/**
 * @brief Payload of a token; which member is valid depends on token_t::name.
 *
 * i for TOK_INT_LIT and TOK_BOOL, d for TOK_DOUBLE_LIT, s for TOK_ID and
 * TOK_STRING_LIT, k for TOK_KEYWORD. On TOK_ERROR, i holds the error code (1).
 */
typedef union {
    int i;              ///< integer value or boolean (0 / 1)
    double d;           ///< double value
    string_t s;         ///< text, owned by the token
    keyword_t k;        ///< keyword identifier
} token_value_t;

/** @brief One lexical unit with its source position. */
typedef struct {
    tok_name_t name;        ///< token type
    token_value_t value;    ///< payload, see token_value_t
    unsigned line;          ///< line of the token, starting at 1
    unsigned column;        ///< column in the line
    unsigned block;         ///< number of leading spaces on the line (not the stack depth)
} token_t;


/**
 * @brief Reads the next token from stdin.
 *
 * Returns one TOK_INDENT / TOK_DEDENT per opened / closed block. A lexical
 * error is returned as TOK_ERROR with value.i = 1 and a message on stderr;
 * allocation failures exit with code 99.
 *
 * @return the next token; the caller releases it with delete_token()
 */
token_t get_token(void);

/**
 * @brief Resets a token's string so that it is safe to delete.
 * @param token token to initialise
 */
void init_token(token_t *token);

/**
 * @brief Frees the string of TOK_ID / TOK_STRING_LIT tokens, others are left untouched.
 * @param token token to release
 */
void delete_token(token_t *token);

/**
 * @brief Allocates an empty string. Exits with code 99 if the allocation fails.
 * @param str string to initialise
 */
void str_init(string_t *str);

/**
 * @brief Appends one character, growing the buffer when needed.
 * @param str target string, initialised on first use
 * @param c   character to append
 */
void char_push(string_t *str, char c);

extern const char *const tok_names[];

#endif
