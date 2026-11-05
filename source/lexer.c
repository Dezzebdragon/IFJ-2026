#include "lexer.h"

#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"
#include "ctype.h"
#include "string.h"

#define STRING_INIT_SIZE 10

const char *const tok_names[] = {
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
  [TYPE] = "Type",
};

void str_init(string_t *str)
{
    str->data = malloc(STRING_INIT_SIZE);
    if(str->data == NULL) {
        fprintf(stderr, "Error: Memory allocation failed in str_init\n");
        exit(EXIT_FAILURE); // TODO: handle exit codes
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
            exit(EXIT_FAILURE); // TODO: handle exit codes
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
    static bool inside_parenth = 0; // flag to skip newline inside parenthesis
    state_t state = STATE_DEFAULT;
    token_t token;
    init_token(&token);

    int c;
    while(1) {
        c = getchar();
        switch(state) {
            case STATE_DEFAULT:
            if(c == '@') {
                char_push(&token.value.s, (char)c);
                column++;
                state = STATE_INSIDE_ATMAIN;
                break;
            }
            if(isalpha(c) || c == '_') {
                    char_push(&token.value.s, (char)c);
                    column++;
                    state = STATE_INSIDE_ID;
                    break;
                }
                switch (c) {
                    case EOF:
                        fill_token(&token, TOK_EOF, line, column, block);
                        return token;
                    case ' ':
                        if(column == block && !inside_parenth) // spaces at the beginning of the line -- block indentation 
                            block++;
                        column++;
                        // remain in DEFAULT state
                        break;
                    case '\n':
                        if(inside_parenth) {
                            // considered as basic white space
                            column = 0;
                            line++;
                            break;
                        }
                        else {
                            column++;
                            fill_token(&token, TOK_EOL, line, column, block);
                            column = 0;
                            block = 0;
                            line++;
                            return token;
                        }
                    
                    // single character tokens
                    case ')':
                        column++;
                        inside_parenth = 0;
                        fill_token(&token, TOK_R_PARENTH, line, column, block);
                        return token;
                    case '[':
                        column++;
                        fill_token(&token, TOK_L_BRACKET, line, column, block);
                        return token;
                    case ']':
                        column++;
                        fill_token(&token, TOK_R_BRACKET, line, column, block);
                        return token;
                    case ':':
                        column++;
                        fill_token(&token, TOK_COLON, line, column, block);
                        return token;
                    case ';':
                        column++;
                        fill_token(&token, TOK_SEMICOLON, line, column, block);
                        return token;
                    case '*':
                        column++;
                        fill_token(&token, TOK_STAR, line, column, block);
                        return token;
                    case '-':
                        column++;
                        fill_token(&token, TOK_MINUS, line, column, block);
                        return token;
                    case ',':
                        column++;
                        fill_token(&token, TOK_COMMA, line, column, block);
                        return token;
                    case '.':
                        column++;
                        fill_token(&token, TOK_DOT, line, column, block);
                        return token;

                    // potentially double character tokes -- first part
                    case '(':
                        column++;
                        state = STATE_L_PARENTH;
                        break;
                    case '=':
                        column++;
                        state = STATE_EQL;
                        break;
                    case '&':
                        column++;
                        state = STATE_AND;
                        break;
                    case '|':
                        column++;
                        state = STATE_OR;
                        break;
                    case '"':
                        column++;
                        state = STATE_QUOTE;
                        str_init(&token.value.s);
                        break;
                    case '<':
                        column++;
                        state = STATE_LESS;
                        break;
                    case '>':
                        column++;
                        state = STATE_GREATER;
                        break;
                    case '!':
                        column++;
                        state = STATE_NOT;
                        break;
                    case '+':
                        column++;
                        state = STATE_PLUS;
                        break;
                    case '/':
                        column++;
                        state = STATE_DIVIDE;
                        break;
                }
                break;
            default:
                fprintf(stderr, "Error: Unknown character '%c' at line %u, column %u\n", c, line, column);
                exit(EXIT_FAILURE); // TODO: handle exit codes
                //TODO: handle the rest of the unknown characters and states
            //break;
            // potentially double character tokes -- second part
            case STATE_INSIDE_ATMAIN:
                if(isalpha(c)) {
                    char_push(&token.value.s, (char)c);
                    column++;
                    break;
                }
                else {
                    ungetc(c, stdin);
                    if(token.value.s.length == 5 && strcmp(token.value.s.data, "@main") == 0) {
                        free(token.value.s.data); // free the string memory
                        token.value.s.data = NULL;
                        fill_token(&token, TOK_ATMAIN, line, column, block);
                        return token;
                    } 
                    else {
                        fprintf(stderr, "Error: Invalid @ usage at line %u, column %u\n", line, column);
                        exit(EXIT_FAILURE); // TODO: handle exit codes
                    }
                } 
            case STATE_INSIDE_ID:
                if(isalnum(c) || c == '_') {
                    char_push(&token.value.s, (char)c);
                    column++;
                }
                else {
                    ungetc(c, stdin);
                    if(token.value.s.length == 1 && token.value.s.data[0] == '_') {
                        free(token.value.s.data); // free the string memory
                        token.value.s.data = NULL;
                        fill_token(&token, TOK_UNDERSCORE, line, column, block);
                        return token;
                    }
                    else if(strcmp(token.value.s.data, "true") == 0) {
                        free(token.value.s.data); // problem in the union with memory sharing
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
                        fill_token(&token, TOK_ID, line, column, block);
                        return token;
                    }
                }
                break;
            case STATE_DIVIDE:
                if(c == '/') {
                    column++;
                    state = STATE_INSIDE_LINE_COMMENT;
                }
                else if(c == '*') {
                    column++;
                    state = STATE_INSIDE_BLOCK_COMMENT;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_DIV, line, column, block);
                    return token;
                }
                break;
            case STATE_INSIDE_LINE_COMMENT:
                if(c == '\n') {
                    column++;
                    fill_token(&token, TOK_EOL, line, column, block);
                    column = 0;
                    block = 0;
                    line++;
                    return token;
                }
                else if(c == EOF) {
                    fill_token(&token, TOK_EOF, line, column, block);
                    return token;
                }
                else {
                    column++;
                }
                break;
            case STATE_INSIDE_BLOCK_COMMENT:
                if(c == '*') {
                    column++;
                    //state = STATE_BLOCK_COMMENT_STAR;
                }
                else if(c == '\n') {
                    line++;
                    column = 0;
                }
                
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated block comment at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
    
            break;
            // TODO: handle nested block comments
            case STATE_PLUS:
                if(c == '+') {
                    column++;
                    fill_token(&token, TOK_CONCAT, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_PLUS, line, column, block);
                    return token;
                }
                break;
            case STATE_NOT:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_NOT_EQ, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_NOT, line, column, block);
                    return token;
                }
                break;
            case STATE_LESS:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_LESS_EQ, line, column, block);
                    return token;
                }
                else if(c == '-') {
                    column++;
                    fill_token(&token, TOK_LEFT_ARROW, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_LESS, line, column, block);
                    return token;
                }
                break;
            case STATE_GREATER:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_GREATER_EQ, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_GREATER, line, column, block);
                    return token;
                }
                break;  
            case STATE_L_PARENTH:
                if(c == ')') {
                    column++;
                    fill_token(&token, TOK_UNIT, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    inside_parenth = 1;
                    fill_token(&token, TOK_L_PARENTH, line, column, block);
                    return token;
                }
                break;
            case STATE_EQL:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_EQUALS, line, column, block);
                    return token;
                }
                else if(c == '>') {
                    column++;
                    fill_token(&token, TOK_RIGHT_FAT__ARROW, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_ASSIGN, line, column, block);
                    return token;
                }
                // state returns to DEFAULT by calling function again 
                break;
            case STATE_AND:
                if(c == '&') {
                    column++;
                    fill_token(&token, TOK_AND, line, column, block);
                    return token;
                }
                else {
                    //ungetc(c, stdin);
                    fprintf(stderr, "Error: Invalid token '&' at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes

                }
                break;
            case STATE_OR:
                if(c == '|') {
                    column++;
                    fill_token(&token, TOK_OR_2, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_OR_1, line, column, block);
                    return token;
                }
                break;
            case STATE_QUOTE:
                if(c == '"') {
                    column++;
                    state = STATE_QUOTE_2;
                }
                else if(c == '\\') {
                    column++;
                    state = STATE_ESCAPE;
                }
                else if(c == '\n' || c == EOF) {
                    fprintf(stderr, "Error: Unterminated string literal at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                else {
                    char_push(&token.value.s, (char)c);
                    column++;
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
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                else {
                    fprintf(stderr, "Error: Invalid escape sequence '\\%c' at line %u, column %u\n", c, line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                column++;
                state = STATE_INSIDE_STRING;
                break;
            case STATE_QUOTE_2:
                if(c == '"') {
                    column++;
                    state = STATE_MULTILINE_STRING;
                }
                else
                {
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    //char_push(&token.value.s, '\0');
                    ungetc(c, stdin);
                    return token;
                }
                break;
            case STATE_INSIDE_STRING:
                if(c == '"') {
                    column++;
                    //char_push(&token.value.s, '\0');
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    return token;
                }
                    else if(c == '\\') {
                        column++;
                        state = STATE_ESCAPE;
                    }
                    else if(c == '\n' || c == EOF) {
                        fprintf(stderr, "Error: Unterminated string literal at line %u, column %u\n", line, column);
                        exit(EXIT_FAILURE); // TODO: handle exit codes
                    }
                    else {
                        char_push(&token.value.s, (char)c);
                        column++;
                    }
                break;
            case STATE_MULTILINE_STRING:
                if(c == '"') {
                    column++;
                    state = STATE_MULTILINE_STRING_END_1;
                }
                else if(c == '\n') {
                    char_push(&token.value.s, '\n');
                    line++;
                    column = 0;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                else {
                    char_push(&token.value.s, (char)c);
                    column++;
                    //state = STATE_MULTILINE_STRING;
                }
                break;
            case STATE_MULTILINE_STRING_END_1:
                if(c == '"') {
                    column++;
                    state = STATE_MULTILINE_STRING_END_2;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                else {
                    char_push(&token.value.s, '"');
                    ungetc(c, stdin);
                    state = STATE_MULTILINE_STRING;
                }
                break;
            case STATE_MULTILINE_STRING_END_2:
                if(c == '"') {
                    column++;
                    //char_push(&token.value.s, '\0');
                    fill_token(&token, TOK_STRING_LIT, line, column, block);
                    return token;
                }
                else if(c == EOF) {
                    fprintf(stderr, "Error: Unterminated multiline string at line %u, column %u\n", line, column);
                    exit(EXIT_FAILURE); // TODO: handle exit codes
                }
                else {
                    char_push(&token.value.s, '"');
                    char_push(&token.value.s, '"');
                    ungetc(c, stdin);
                    state = STATE_MULTILINE_STRING;
                }
                break;


        }
    }
    
    return token;
}