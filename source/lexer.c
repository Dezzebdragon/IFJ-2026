#include "lexer.h"

#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"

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
        exit(EXIT_FAILURE);
    }
    str->length = 0;
    str->allocated = STRING_INIT_SIZE;
    str->data[0] = '\0';
}

void char_push(string_t *str, char c){
    if(str->length + 1 >= str->allocated){
        size_t new_size = str->allocated * 2;
        char *tmp = realloc(str->data, new_size);
        if(tmp == NULL){
            fprintf(stderr, "Error: Memory allocation failed in char_push\n");
            free(str->data);
            exit(EXIT_FAILURE);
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

                }
                break;

            // potentially double character tokes -- second part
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
            case STATE_EQL:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_EQUALS, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_ASSIGN, line, column, block);
                    return token;
                }
                // state returns to DEFAULT by calling function again 
            case STATE_AND:
                if(c == '&') {
                    column++;
                    fill_token(&token, TOK_AND_2, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_AND_1, line, column, block);
                    return token;
                }
            case STATE_OR:
                if(c == '&') {
                    column++;
                    fill_token(&token, TOK_OR_2, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_OR_1, line, column, block);
                    return token;
                }

        }
    }
    
    return token;
}