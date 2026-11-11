#include "lexer.h"

#include "stdio.h"

// lookup table for debuging -- by AI
static const char *tok_name(tok_name_t tok)
{
    static const char *names[] = {
        "TOK_ERROR",
        "TOK_EOF",
        "TOK_EOL",
        "TOK_INDENT",
        "TOK_DEDENT",
        "TOK_L_PARENTH",
        "TOK_R_PARENTH",
        "TOK_L_BRACKET",
        "TOK_R_BRACKET",
        "TOK_ASSIGN",
        "TOK_EQUALS",
        "TOK_COLON",
        "TOK_SEMICOLON",
        "TOK_AND",
        "TOK_OR_1",
        "TOK_OR_2",
        "TOK_STAR",
        "TOK_LESS",
        "TOK_GREATER",
        "TOK_LESS_EQ",
        "TOK_GREATER_EQ",
        "TOK_NOT",
        "TOK_NOT_EQ",
        "TOK_LEFT_ARROW",
        "TOK_PLUS",
        "TOK_CONCAT",
        "TOK_MINUS",
        "TOK_DIV",
        "TOK_UNDERSCORE",
        "TOK_COMMA",
        "TOK_ATMAIN",
        "TOK_RIGHT_FAT__ARROW",
        "TOK_DOT",
        "TOK_BOOL",
        "TOK_DOT_STAR",
        "TOK_ID",
        "TOK_STRING_LIT",
        "TOK_KEYWORD",
        "TOK_INT_LIT",
        "TOK_DOUBLE_LIT"
    };

    if ((unsigned)tok >= sizeof names / sizeof names[0])
        return "UNKNOWN_TOKEN";

    return names[tok];
}

int main(void)
{
    token_t token;

    printf("----- DEBUG INFO -----\n");
    do {
        token = get_token();

        printf("name: %s line: %d column: %d block: %d | ", tok_name(token.name), token.line, token.column, token.block);

        if(token.name == TOK_INT_LIT) printf("int value: %d\n", token.value.i);
        else if(token.name == TOK_DOUBLE_LIT) printf("double value: %f\n", token.value.d);
        else if(token.name == TOK_KEYWORD) printf("keyword: %d\n", token.value.k);
        else if(token.name == TOK_ID) printf("%s\n", token.value.s.data);

        else if(token.name == TOK_BOOL) printf("bool value: %d\n", token.value.i);
        else printf("\n");

        delete_token(&token);
    } while(token.name != TOK_EOF && token.name != TOK_ERROR);
}