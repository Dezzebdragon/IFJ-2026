/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00), Viktor  Ševčík (xsevciv00)
*/

#include "lexer.h"

#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"
#include "ctype.h"
#include "string.h"
#include "math.h"

#define STRING_INIT_SIZE 10

#define KEYWORD_COUNT 22
const char *const keyword_names[KEYWORD_COUNT] = {
  [DEF] = "def",
  [DO] = "do",
  [DOUBLE] = "Double",
  [ELSE] = "else",
  [IF] = "if",
  [IMPORT] = "import",
  [INT] = "Int",
  [RETURN] = "return",
  [STRING] = "String",
  [THEN] = "then",
  [UNIT] = "Unit",
  [VAL] = "val",
  [VAR] = "var",
  [WHILE] = "while",
  [BOOLEAN] = "Boolean",
  [CASE] = "case",  
  [CLASS] = "class",
  [EXTENSION] = "extension",
  [FOR] = "for",
  [LIST] = "List",
  [MATCH] = "match",
  [TYPE] = "type",
};

void str_init(string_t *str)
{
    str->data = malloc(STRING_INIT_SIZE);
    if(str->data == NULL) {
        fprintf(stderr, "Error: Memory allocation failed in str_init\n");
        exit(99); //internal error
    }
    str->length = 0;
    str->allocated = STRING_INIT_SIZE;
    str->data[0] = '\0';
}

void char_push(string_t *str, char c){
    if(str->data == NULL) {
        str_init(str);
    }
    if(str->length + 1 >= str->allocated){
        size_t new_size = str->allocated * 2;
        char *tmp = realloc(str->data, new_size);
        if(tmp == NULL){
            fprintf(stderr, "Error: Memory allocation failed in char_push\n");
            free(str->data);
            exit(99); // internal error
        }
        str->data = tmp;
        str->allocated = new_size;
    }
    str->data[str->length] = c;
    str->length++;
    str->data[str->length] = '\0';
}

void init_token(token_t *token)
{
    token->value.s.data = NULL;
    token->value.s.length = 0;
    token->value.s.allocated = 0;
}

void delete_token(token_t *token)
{
    if(token->name == TOK_STRING_LIT || token->name == TOK_ID) {
        free(token->value.s.data);
        token->value.s.data = NULL;
        token->value.s.length = 0;
        token->value.s.allocated = 0;
    }
}

void fill_token(token_t *t, tok_name_t n, unsigned l, unsigned c, unsigned b)
{
    t->name = n;
    t->line = l;
    t->column = c;
    t->block = b;
}

token_t get_token(void)
{
    static unsigned line = 1;
    static unsigned column = 0;
    static unsigned block = 0;
    static unsigned *indent_stack = NULL; // widths of currently open blocks
    static size_t indent_depth = 0;     // number of open blocks
    static size_t indent_cap = 0;   // allocated entries
    static bool line_start = true;
    static bool tab_in_indent = false;
    static bool indent_counted = false;
    static unsigned paren_depth = 0; // nesting level of parentheses, newline inside is whitespace
    state_t state = STATE_DEFAULT;
    unsigned comment_depth = 0;
    bool comment_multiline = false; // does the block comment contain \n?
    token_t token;
    init_token(&token);

    int c;
    while(1) {
        c = getchar();
        column++;
        switch(state) {

            // Outside token

            // IDs
            case STATE_DEFAULT:
                if(line_start && c != ' ' && c != '\t' && c != '\n' && c != EOF && c != '/') {
                    if(tab_in_indent){
                        fprintf(stderr, "Error: TAB in indentation at line %u, column %u\n", line, column);
                        fill_token(&token, TOK_ERROR, line, column, block);
                        token.value.i = 1;
                        return token;
                    }
                    unsigned top = indent_depth > 0 ? indent_stack[indent_depth - 1] : 0;
            if(block != top) {
                ungetc(c, stdin);
                column--;
                if(block > top) {
                    if(indent_depth == indent_cap) {
                        size_t new_cap = indent_cap == 0 ? 8 : indent_cap * 2;
                        unsigned *tmp = realloc(indent_stack, new_cap * sizeof *tmp);
                        if(tmp == NULL) {
                            fprintf(stderr, "Error: Memory allocation failed in indent stack\n");
                            exit(99); // internal error
                        }
                        indent_stack = tmp;
                        indent_cap = new_cap;
                    }
                    indent_stack[indent_depth++] = block; // open one block of any width
                    fill_token(&token, TOK_INDENT, line, column, block);
                } else {
                    indent_depth--; // close one block
                    fill_token(&token, TOK_DEDENT, line, column, block);
                }
                return token;
            }

                    line_start = false;
                }
                if(c == '@') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_INSIDE_ATMAIN;
                    break;
                }
                if(isalpha(c) || c == '_') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_INSIDE_ID;
                    break;
                }
            
            // Number literals
                if(isdigit(c)) {
                    if(c == '0') {
                        state = STATE_ZERO;
                    }
                    else {
                        char_push(&token.value.s, (char)c);
                        state = STATE_INT;
                    }
                    break;
                }
                if(c == '.') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_DOT; // '.', '.*' or Double literal like .5
                    break;
                }
                switch (c) {

                    // whitespace and special characters
                    case EOF:
                        if(!line_start) {
                            line_start = true;
                            block = 0;
                            fill_token(&token, TOK_EOL, line, column, block);
                            return token;
                        }
                        if(indent_depth > 0) {
                            indent_depth--;
                            fill_token(&token, TOK_DEDENT, line, column, block);
                            return token;
                        }
                        free(indent_stack);
                        indent_stack = NULL;
                        indent_cap = 0;

                        fill_token(&token, TOK_EOF, line, column, block);
                        return token;
                    case ' ':
                        if(line_start && !indent_counted) {
                            block++;
                        }
                        break;
                    case '\t':
                        if(line_start) {
                            tab_in_indent = true;
                        }
                        break;
                    case '\n':
                        column = 0;
                        line++;
                        if(paren_depth > 0) {
                            // newline inside parentheses is whitespace
                            break;
                        }
                        block = 0;
                        indent_counted = false;
                        tab_in_indent = false;
                        if(line_start) {
                            break; // ignore empty lines
                        }
                        line_start = true;
                        fill_token(&token, TOK_EOL, line - 1, column, block);
                        return token;
                    
                    // single character tokens
                    case '(':
                        paren_depth++;
                        fill_token(&token, TOK_L_PARENTH, line, column, block);
                        return token;
                    case ')':
                        if(paren_depth > 0)
                            paren_depth--;
                        // else -- error?
                        fill_token(&token, TOK_R_PARENTH, line, column, block);
                        return token;
                    case '[':
                        fill_token(&token, TOK_L_BRACKET, line, column, block);
                        return token;
                    case ']':
                        fill_token(&token, TOK_R_BRACKET, line, column, block);
                        return token;
                    case ':':
                        fill_token(&token, TOK_COLON, line, column, block);
                        return token;
                    case ';':
                        fill_token(&token, TOK_SEMICOLON, line, column, block);
                        return token;
                    case '*':
                        fill_token(&token, TOK_STAR, line, column, block);
                        return token;
                    case '-':
                        fill_token(&token, TOK_MINUS, line, column, block);
                        return token;
                    case ',':
                        fill_token(&token, TOK_COMMA, line, column, block);
                        return token;

                    // potentially double character tokes -- first part
                    case '=':
                        state = STATE_EQL;
                        break;
                    case '&':
                        state = STATE_AND;
                        break;
                    case '|':
                        state = STATE_OR;
                        break;
                    case '"':
                        state = STATE_QUOTE;
                        str_init(&token.value.s);
                        break;
                    case '<':
                        state = STATE_LESS;
                        break;
                    case '>':
                        state = STATE_GREATER;
                        break;
                    case '!':
                        state = STATE_NOT;
                        break;
                    case '+':
                        state = STATE_PLUS;
                        break;
                    case '/':
                        if(line_start) indent_counted = true;
                        state = STATE_DIVIDE;
                        break;
                    case '\r':
                        break;
                    default:
                        fprintf(stderr, "Error: Unknown character '%c' at line %u, column %u\n", c, line, column);
                        fill_token(&token, TOK_ERROR, line, column, block);
                        token.value.i = 1;
                        return token;
                }
                break;
            default:
                fprintf(stderr, "Error: Unknown character '%c' at line %u, column %u\n", c, line, column);
                exit(99); // internal error: unknown lexer state
                //TODO: handle the rest of the unknown characters and states
            //break;

            // Inside token

            // @main
            case STATE_INSIDE_ATMAIN:
                if(isalpha(c)) {
                    char_push(&token.value.s, (char)c);
                    break;
                }
                ungetc(c, stdin);
                column--;
                if(strcmp(token.value.s.data, "@main") == 0) {
                    free(token.value.s.data); // the text is not needed anymore
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ATMAIN, line, column, block);
                    return token;
                }
                fprintf(stderr, "Error: Invalid @ usage at line %u, column %u\n", line, column);
                free(token.value.s.data);
                fill_token(&token, TOK_ERROR, line, column, block);
                token.value.i = 1;
                return token;

            // ID
            case STATE_INSIDE_ID:
                if(isalnum(c) || c == '_') {
                    char_push(&token.value.s, (char)c);
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    if(token.value.s.length == 1 && token.value.s.data[0] == '_') {
                        free(token.value.s.data); // free the string memory
                        token.value.s.data = NULL;
                        fill_token(&token, TOK_UNDERSCORE, line, column, block);
                        return token;
                    }
                    else if(strcmp(token.value.s.data, "true") == 0) {
                        free(token.value.s.data); // value is a union -- free the string before overwriting it
                        token.value.i = 1;
                        fill_token(&token, TOK_BOOL, line, column, block);
                        return token;
                    }
                    else if(strcmp(token.value.s.data, "false") == 0) {
                        free(token.value.s.data); // same as above
                        token.value.i = 0;
                        fill_token(&token, TOK_BOOL, line, column, block);
                        return token;
                    }
                    else {
                        for(unsigned keyw_idx = 0; keyw_idx < KEYWORD_COUNT; keyw_idx++) {
                            if(strcmp(token.value.s.data, keyword_names[keyw_idx]) == 0) {
                                free(token.value.s.data);
                                fill_token(&token, TOK_KEYWORD, line, column, block);
                                token.value.k = keyw_idx;
                                return token;
                            }
                        }

                        fill_token(&token, TOK_ID, line, column, block);
                        return token;
                    }
                }
                break;

            // Comments
            case STATE_DIVIDE:
                if(c == '/') {
                    state = STATE_INSIDE_LINE_COMMENT;
                }
                else if(c == '*') {
                    comment_depth = 1;
                    comment_multiline = false;
                    state = STATE_INSIDE_BLOCK_COMMENT;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    line_start = false;
                    fill_token(&token, TOK_DIV, line, column, block);
                    return token;
                }
                break;
            case STATE_INSIDE_LINE_COMMENT:
                if(c == '\n' || c == EOF) {
                    if(c == '\n') {
                        ungetc(c, stdin);
                        column--;
                    }
                    state = STATE_DEFAULT;
                }
                break;
            case STATE_INSIDE_BLOCK_COMMENT:
                if(c == '*') {
                    state = STATE_BLOCK_COMMENT_STAR;
                }
                else if(c == '/') {
                    state = STATE_BLOCK_COMMENT_SLASH;
                }
                else if(c == '\n') {
                    comment_multiline = true;
                    line++;
                    column = 0;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated block comment at line %u, column %u\n", line, column);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;
            case STATE_BLOCK_COMMENT_STAR:
                if(c == '/') { // '*/'
                    comment_depth--;
                    if(comment_depth > 0) {
                        state = STATE_INSIDE_BLOCK_COMMENT; // still inside outer comment
                    }
                    else if(comment_multiline && !paren_depth) {
                        state = STATE_AFTER_BLOCK_COMMENT; // comment acts as EOL
                    }
                    else {
                        state = STATE_DEFAULT; // comment acts as whitespace
                    }
                }
                else if(c != '*') { // '**/' -- stay, otherwise reprocess char inside comment
                    ungetc(c, stdin);
                    column--;
                    state = STATE_INSIDE_BLOCK_COMMENT;
                }
                break;
            case STATE_BLOCK_COMMENT_SLASH:
                if(c == '*') { // nested '/*'
                    comment_depth++;
                    state = STATE_INSIDE_BLOCK_COMMENT;
                }
                else if(c != '/') { // '//*' -- stay, otherwise reprocess char inside comment
                    ungetc(c, stdin);
                    column--;
                    state = STATE_INSIDE_BLOCK_COMMENT;
                }
                break;
            case STATE_AFTER_BLOCK_COMMENT:
                if(c == '\n' || c == EOF) {
                    if(c == '\n') {
                        ungetc(c, stdin);
                        column--;
                    }
                    state = STATE_DEFAULT;
                }
                else if(c != ' ' && c != '\t' && c != '\r') {
                    fprintf(stderr, "Error: Token after multiline block comment at line %u, column %u\n", line, column);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;

            // Number literals
            case STATE_ZERO:
                if(isdigit(c)) {
                    fprintf(stderr, "Error: Nonzero literal starting with zero at line %u, column %u\n", line, column);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else if(c == '.') {
                    char_push(&token.value.s, '0');
                    char_push(&token.value.s, (char)c);
                    state = STATE_DOT;
                }
                else if(c == 'e' || c == 'E') {
                    char_push(&token.value.s, '0');
                    char_push(&token.value.s, (char)c);
                    state = STATE_EXP_SIGN;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_INT_LIT, line, column, block);
                    token.value.i = 0;
                    return token;
                }
                break;
            case STATE_INT:
                if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                }
                else if(c == '_') {
                    state = STATE_INT_US;
                }
                else if (c == '.') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_DOT;
                }
                else if(c == 'e' || c == 'E') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_EXP_SIGN;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    int tmp = atoi(token.value.s.data);
                    free(token.value.s.data);
                    fill_token(&token, TOK_INT_LIT, line, column, block);
                    token.value.i = tmp;
                    return token;
                }
                break;
            case STATE_INT_US:
                if(c == '_') {
                    // same state
                }
                else if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                    state = STATE_INT;

                }
                else {
                    fprintf(stderr, "Error: '_' not between digits at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;
            case STATE_DOT:
                if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                    state = STATE_FRACT;
                }
                else if(c == '*') {
                    free(token.value.s.data);
                    fill_token(&token, TOK_DOT_STAR, line, column, block);
                    return token;
                }
                else if(token.value.s.length == 1) {
                    // lone '.' (member access, e.g. a.b) -- not part of a number
                    ungetc(c, stdin);
                    column--;
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_DOT, line, column, block);
                    return token;
                }
                else {
                    fprintf(stderr, "Error: '.' not before digit at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;
            case STATE_FRACT:
                if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                }
                else if(c == '_') {
                    state = STATE_FRACT_US;
                }
                else if(c == 'e' || c == 'E') {
                    char_push(&token.value.s, (char)c);
                    state = STATE_EXP_SIGN;
                }
                else {
                    if(c != 'd' && c != 'D') {
                        ungetc(c, stdin);
                        column--;
                    }
                    char **endptr = NULL;
                    double tmp = strtod(token.value.s.data, endptr);
                    free(token.value.s.data);
                    if(isinf(tmp)) {
                        fprintf(stderr, "Error: Double literal out of range at line %u, column %u\n", line, column);
                        fill_token(&token, TOK_ERROR, line, column, block);
                        token.value.i = 1;
                        return token;
                    }

                    fill_token(&token, TOK_DOUBLE_LIT, line, column, block);
                    token.value.d = tmp;
                    return token;
                }
                break;
            case STATE_FRACT_US:
                if(c == '_') {
                    // same state
                }
                else if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                    state = STATE_FRACT;

                }
                else {
                    fprintf(stderr, "Error: '_' not between digits at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;
            case STATE_EXP_SIGN:
                if(c == '-' || c == '+') {
                    char_push(&token.value.s, (char)c);
                    c = getchar();
                    column++;
                }
                if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                    state = STATE_EXP;
                }
                else {
                    fprintf(stderr, "Error: empty exponent at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;
            case STATE_EXP:
                if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                }
                else if(c == '_') {
                    state = STATE_EXP_US;
                }
                else {
                    if(c != 'd' && c != 'D') {
                        ungetc(c, stdin);
                        column--;
                    }
                    char **endptr = NULL;
                    double tmp = strtod(token.value.s.data, endptr);
                    free(token.value.s.data);
                    if(isinf(tmp)) {
                        fprintf(stderr, "Error: Double literal out of range at line %u, column %u\n", line, column);
                        fill_token(&token, TOK_ERROR, line, column, block);
                        token.value.i = 1;
                        return token;
                    }

                    fill_token(&token, TOK_DOUBLE_LIT, line, column, block);
                    token.value.d = tmp;
                    return token;
                }
                break;
            case STATE_EXP_US:
                if(c == '_') {
                    // same state
                }
                else if(isdigit(c)) {
                    char_push(&token.value.s, (char)c);
                    state = STATE_EXP;

                }
                else {
                    fprintf(stderr, "Error: '_' not between digits at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                break;

            // potentially double character tokes -- second part
            case STATE_PLUS:
                if(c == '+') {
                    fill_token(&token, TOK_CONCAT, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_PLUS, line, column, block);
                    return token;
                }
                break;
            case STATE_NOT:
                if(c == '=') {
                    fill_token(&token, TOK_NOT_EQ, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_NOT, line, column, block);
                    return token;
                }
                break;
            case STATE_LESS:
                if(c == '=') {
                    fill_token(&token, TOK_LESS_EQ, line, column, block);
                    return token;
                }
                else if(c == '-') {
                    fill_token(&token, TOK_LEFT_ARROW, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_LESS, line, column, block);
                    return token;
                }
                break;
            case STATE_GREATER:
                if(c == '=') {
                    fill_token(&token, TOK_GREATER_EQ, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_GREATER, line, column, block);
                    return token;
                }
                break;  
            case STATE_EQL:
                if(c == '=') {
                    fill_token(&token, TOK_EQUALS, line, column, block);
                    return token;
                }
                else if(c == '>') {
                    fill_token(&token, TOK_RIGHT_FAT__ARROW, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_ASSIGN, line, column, block);
                    return token;
                }
                // state returns to DEFAULT by calling function again 
                break;
            case STATE_AND:
                if(c == '&') {
                    fill_token(&token, TOK_AND, line, column, block);
                    return token;
                }
                else {
                    //ungetc(c, stdin); column--;
                    fprintf(stderr, "Error: Invalid token '&' at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;

                }
                break;
            case STATE_OR:
                if(c == '|') {
                    fill_token(&token, TOK_OR_2, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    column--;
                    fill_token(&token, TOK_OR_1, line, column, block);
                    return token;
                }
                break;

            // string literals
            case STATE_QUOTE:
                if(c == '"') {
                    state = STATE_QUOTE_2;
                }
                else if(c == '\\') {
                    state = STATE_ESCAPE;
                }
                else if(c == '\n' || c == EOF) {
                    fprintf(stderr, "Error: Unterminated string literal at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else {
                    char_push(&token.value.s, (char)c);
                    state = STATE_INSIDE_STRING;
                }
                break;
            case STATE_ESCAPE:
                if (c == 'n') {
                    char_push(&token.value.s, '\n');
                }
                else if (c == 't') {
                    char_push(&token.value.s, '\t');
                }
                else if (c == '\\') {
                    char_push(&token.value.s, '\\');
                }
                else if(c == 'r') {
                    char_push(&token.value.s, '\r');
                }
                else if(c == '"') {
                    char_push(&token.value.s, '"');
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated string literal at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else {
                    fprintf(stderr, "Error: Invalid escape sequence '\\%c' at line %u, column %u\n", c, line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                state = STATE_INSIDE_STRING;
                break;
            case STATE_QUOTE_2:
                if(c == '"') {
                    state = STATE_MULTILINE_STRING;
                }
                else
                {
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    //char_push(&token.value.s, '\0');
                    ungetc(c, stdin);
                    column--;
                    return token;
                }
                break;
            case STATE_INSIDE_STRING:
                if(c == '"') {
                    //char_push(&token.value.s, '\0');
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    return token;
                }
                    else if(c == '\\') {
                        state = STATE_ESCAPE;
                    }
                    else if(c == '\n' || c == EOF) {
                        fprintf(stderr, "Error: Unterminated string literal at line %u, column %u\n", line, column);
                        free(token.value.s.data);
                        token.value.s.data = NULL;
                        fill_token(&token, TOK_ERROR, line, column, block);
                        token.value.i = 1;
                        return token;
                    }
                    else {
                        char_push(&token.value.s, (char)c);
                    }
                break;
            case STATE_MULTILINE_STRING:
                if(c == '"') {
                    state = STATE_MULTILINE_STRING_END_1;
                }
                else if(c == '\n') {
                    char_push(&token.value.s, '\n');
                    line++;
                    column = 0;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else {
                    char_push(&token.value.s, (char)c);
                    //state = STATE_MULTILINE_STRING;
                }
                break;
            case STATE_MULTILINE_STRING_END_1:
                if(c == '"') {
                    state = STATE_MULTILINE_STRING_END_2;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else {
                    char_push(&token.value.s, '"');
                    ungetc(c, stdin);
                    column--;
                    state = STATE_MULTILINE_STRING;
                }
                break;
            case STATE_MULTILINE_STRING_END_2:
                if(c == '"') {
                    //char_push(&token.value.s, '\0');
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    return token;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    free(token.value.s.data);
                    token.value.s.data = NULL;
                    fill_token(&token, TOK_ERROR, line, column, block);
                    token.value.i = 1;
                    return token;
                }
                else {
                    char_push(&token.value.s, '"');
                    char_push(&token.value.s, '"');
                    ungetc(c, stdin);
                    column--;
                    state = STATE_MULTILINE_STRING;
                }
                break;


        }
    }
    
    return token;
}