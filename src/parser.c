/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/

#include "parser.h"
#include "semantic.h"
#include "sym_table.h"
#include "precedence_table.h"
#include <string.h>
#include <stdio.h> 
#include  <stdlib.h> 
#include "error.h"
#include "codegen.h"

static token_t peek_token;
static tstack sym_s;
static ast_t prog;

static stack pre_s;      
static stack pre_p;

static char *cur_func = NULL;
static bool has_main = false;

void program_end(){
    sym_dispose(&sym_s);
    ast_dispose(&prog);
    prec_stack_dispose(&pre_s);
    prec_stack_dispose(&pre_p);
}

void exit_error(err_code_t err, char *msg){
    program_end();
    fprintf(stderr, "Error %d: %s\n",
            err, msg);
    exit(err);
}

/**
 * @brief adds a predefined funcktion, method and types into symtablw
 * @param s symtable stack
 * @param name name of injected function
 * @param ret return type of injected function
 * @param count parameter count of injected function
 * @param params types of parameters of  injected function
 * 
 */
static void sym_add_builtin(char *name, type_t *ret, int count, const type_kind_t *params){
    tdata d = {0};
    d.kind = SYM_BUILTIN;
    d.state = STATE_KNOWN;
    d.type = ret;

    for (int i = 0; i < count; i++){
        type_t p = { params[i], NULL, NULL };
        if (!sym_add_param(&d, "p", &p)){
            exit_error(ERR_INTERNAL, "failed to allocate memory for built-in parameter");
        }
    }

    if (!sym_insert_global(&sym_s, name, d)){
        exit_error(ERR_INTERNAL, "failed to insert built-in function");
    }
}

/**
 * @brief injects all build in functions to symtable
 * @param s symtable stack
 */
void sym_inject_builtins(){

    //inject build in types
    type_t t_unit = { T_UNIT, NULL, NULL };
    type_t t_int = { T_INT, NULL, NULL };
    type_t t_double = { T_DOUBLE, NULL, NULL };
    type_t t_string = { T_STRING, NULL, NULL };
    type_t t_bool = { T_BOOL, NULL, NULL };

    const type_kind_t p_any[] = { T_ANY };
    const type_kind_t p_double[] = { T_DOUBLE };
    const type_kind_t p_string[] = { T_STRING };
    const type_kind_t p_int[] = { T_INT };
    const type_kind_t p_str_int[] = { T_STRING, T_INT };
    const type_kind_t p_substr[] = { T_STRING, T_INT, T_INT };

    //inject buid in functions
    sym_add_builtin("print",&t_unit,1, p_any);
    sym_add_builtin("readLine",&t_string, 0, NULL);
    sym_add_builtin("readInt",&t_int,0, NULL);
    sym_add_builtin("readDouble", &t_double, 0, NULL);
    sym_add_builtin("toStr",&t_string, 1, p_any);
    sym_add_builtin("toInt",&t_int,1, p_double);
    sym_add_builtin("strLength",&t_int,1, p_string);
    sym_add_builtin("subStr",&t_string, 3, p_substr);
    sym_add_builtin("ord",&t_int,2, p_str_int);
    sym_add_builtin("chr",&t_string, 1, p_int);
    sym_add_builtin("readBoolean", &t_bool, 0, NULL);

    //readIntMaybe ret type
    type_t *int_maybe = type_create(T_UNION);
    if (int_maybe == NULL || !type_append(int_maybe, type_create(T_INT)) || !type_append(int_maybe, type_create(T_UNIT))){
        type_free(int_maybe);
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }

    //readDoubleMaybe ret type
    type_t *dbl_maybe = type_create(T_UNION);
    if (dbl_maybe == NULL || !type_append(dbl_maybe, type_create(T_DOUBLE)) || !type_append(dbl_maybe, type_create(T_UNIT))){
        type_free(dbl_maybe);
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }

    sym_add_builtin("readIntMaybe", int_maybe, 0, NULL);
    sym_add_builtin("readDoubleMaybe", dbl_maybe, 0, NULL);
    
    type_free(int_maybe);
    type_free(dbl_maybe);
}

token_t next_token(){
    token_t tmp = peek_token;
    token_t t = get_token();
    if (t.name == TOK_ERROR){
        exit_error(ERR_LEX, "unrecognised symbol");
    }
    peek_token = t;
    return tmp;
}

bool t_keyword(keyword_t k,  token_t t){
    if (t.name == TOK_KEYWORD && t.value.k == k){
        return true;
    }else {
        return false;
    }
}

bool t_id(char *id,  token_t t){
    if (t.name == TOK_ID){
        if (id != NULL){
            if (strcmp(t.value.s.data, id)){ //returns 0 if true
                return false;
            }else{
                return true;
            }
        }
        return true;
    }
    return false;
    
}

bool t_symbol(tok_name_t n, token_t t){
    if (t.name == n){
        return true;
    }
    return false;
}

bool t_unar(token_t t){
    if (t_symbol(TOK_MINUS, t) || t_symbol(TOK_NOT, t))
    {
        return true;
    }
    return false;
}

bool t_literal(token_t t){
    if (t_symbol(TOK_BOOL, t) || t_symbol(TOK_INT_LIT, t) || t_symbol(TOK_DOUBLE_LIT, t) || t_symbol(TOK_STRING_LIT, t))
    {
        return true;
    }
    return false;
}

//( BOOL INT DOUBLE STRING - !
bool t_vyraz_no_id_if(token_t t){
    if (t_symbol(TOK_L_PARENTH, t) || t_literal(t) || t_unar(t))
    {
        return true;
    }
    return false;
}

//ID if ( BOOL INT DOUBLE STRING - !
bool t_vyraz(token_t t){
    if (t_id(NULL, t) || t_keyword(IF, t) || t_vyraz_no_id_if(t))
    {
        return true;
    }
    return false;
}

//val var return while for
bool t_prikaz(token_t t){
    if (t_vyraz(t) || t_keyword(VAL, t) || t_keyword(VAR, t) || t_keyword(RETURN, t) || t_keyword(WHILE, t) || t_keyword(FOR, t))
    {
        return true;
    }
    return false;
}

//* / + - < <= > >= == != && ||
bool t_operator(token_t t){
    if (t_symbol(TOK_STAR, t) || t_symbol(TOK_DIV, t) || t_symbol(TOK_PLUS, t) || t_symbol(TOK_MINUS, t) || t_symbol(TOK_LESS, t) || t_symbol(TOK_LESS_EQ, t) || t_symbol(TOK_GREATER, t) || t_symbol(TOK_GREATER_EQ, t) || t_symbol(TOK_EQUALS, t) || t_symbol(TOK_NOT_EQ, t) || t_symbol(TOK_AND, t) || t_symbol(TOK_OR_2, t))
    {
        return true;
    }
    return false;
}

//NON TERMINALS

ast_t *n_literal(){
    token_t t;
    type_kind_t kind;

    t = next_token();
    if (t_symbol(TOK_BOOL, t))
    {
        kind = T_BOOL;
    }
    else if (t_symbol(TOK_INT_LIT, t))
    {
        kind = T_INT;
    }
    else if (t_symbol(TOK_DOUBLE_LIT, t))
    {
        kind = T_DOUBLE;
    }
    else if (t_symbol(TOK_STRING_LIT, t))
    {
        kind = T_STRING;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected literal");
        return NULL;
    }

    //literal node
    ast_t *lit = ast_new(AST_LITERAL);
    lit->as.literal.value = t.value;
    lit->type = type_create(kind);
    if (lit->type == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return lit;
}

void n_narg(){
    token_t t;

    if (t_symbol(TOK_COMMA, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        //after ,   problem with foo(a,)
        if (!t_vyraz(peek_token))
        {
            exit_error(ERR_SYNTAX, "expected argument after ','");
        }
        n_vyraz();
        n_narg();
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected ',' or ')'");
    }
}

void n_args(){
    if (t_vyraz(peek_token))
    {
        n_vyraz();
        n_narg();
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected argument or ')'");
    }
}

void n_metoda(){
    token_t t;

    if (t_symbol(TOK_DOT, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        t = next_token();
        if (!t_id(NULL, t))
        {
            exit_error(ERR_SYNTAX, "expected member name after '.'");
        }
        precedence_push(&pre_s, &pre_p, t);

        n_metoda();
    }
    else if (t_symbol(TOK_L_PARENTH, peek_token))
    {
        //call
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        n_args();

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }
        precedence_push(&pre_s, &pre_p, t);

        n_metoda();
    }
    else if (!(t_symbol(TOK_EOL, peek_token) || t_id(NULL, peek_token) || t_keyword(IF, peek_token) || t_keyword(THEN, peek_token) || t_keyword(ELSE, peek_token) || t_keyword(DO, peek_token) || t_keyword(MATCH, peek_token) || t_symbol(TOK_R_PARENTH, peek_token) || t_symbol(TOK_COMMA, peek_token) || t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_RIGHT_FAT__ARROW, peek_token) || t_operator(peek_token)))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol in expression");
    }
    //e, no member or call
}

void n_iterm(){
    if (t_vyraz(peek_token))
    {
        n_vyraz();
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected expression or ')'");
    }
}

void n_term(){
    token_t t;

    if (t_literal(peek_token) || t_id(NULL, peek_token))
    {
        //operand i
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);
    }
    else if (t_symbol(TOK_L_PARENTH, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        n_iterm();

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }
        precedence_push(&pre_s, &pre_p, t);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected operand");
    }
}

void n_operand(){
    n_term();
    n_metoda();
}

void n_operator(){
    token_t t;

    t = next_token();
    if (!t_operator(t))
    {
        exit_error(ERR_SYNTAX, "expected binary operator");
    }
    precedence_push(&pre_s, &pre_p, t);
}

void n_unar(){
    token_t t;

    t = next_token();
    if (!t_unar(t))
    {
        exit_error(ERR_SYNTAX, "expected unary operator");
    }
    precedence_push(&pre_s, &pre_p, t);
}

void n_unarny(){
    if (t_unar(peek_token))
    {
        n_unar();
        n_unarny();
    }
    else if (t_id(NULL, peek_token) || t_literal(peek_token) || t_symbol(TOK_L_PARENTH, peek_token))
    {
        n_operand();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected operand");
    }
}

void n_norvyraz(){
    if (t_operator(peek_token))
    {
        n_operator();
        n_unarny();

        n_norvyraz();
    }
    else if (!(t_symbol(TOK_EOL, peek_token) || t_id(NULL, peek_token) || t_keyword(IF, peek_token) || t_keyword(THEN, peek_token) || t_keyword(ELSE, peek_token) || t_keyword(DO, peek_token) || t_keyword(MATCH, peek_token) || t_symbol(TOK_R_PARENTH, peek_token) || t_symbol(TOK_COMMA, peek_token) || t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_RIGHT_FAT__ARROW, peek_token)))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol in expression");
    }
}

ast_t *n_orvyraz(){
    //case guard, whole expression goes to precedence
    n_unarny();
    n_norvyraz();

    return end_of_exp(&pre_s, &pre_p);
}

void n_nvargs(ast_t **list){
    token_t t;

    if (t_symbol(TOK_COMMA, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_COMMA, t))
        {
            exit_error(ERR_SYNTAX, "expected ','");
        }

        //inserted in n_nvzor
        t = next_token();
        if (!t_id(NULL, t))
        {
            exit_error(ERR_SYNTAX, "expected name in pattern");
        }

        //bound name of class field
        ast_t *field = ast_new(AST_ID);
        field->name = t.value.s.data;
        ast_append(list, field);

        n_nvargs(list);
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected ',' or ')'");
    }
}

void n_vargs(ast_t **list){
    token_t t;

    //inserted in n_nvzor
    if (t_id(NULL, peek_token))
    {
        t = next_token();

        //bound name of class field
        ast_t *field = ast_new(AST_ID);
        field->name = t.value.s.data;
        ast_append(list, field);

        n_nvargs(list);
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected name or ')'");
    }
}

ast_t *n_nvzor(token_t id){
    token_t t;

    if (t_symbol(TOK_COLON, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_COLON, t))
        {
            exit_error(ERR_SYNTAX, "expected ':'");
        }

        //case n: Int
        ast_t *pat = ast_new(AST_CASE_TYPED);
        pat->name = id.value.s.data;
        pat->type = n_datatypes();

        //open block
        if (sym_search_block(&sym_s, pat->name) != NULL)
        {
            exit_error(ERR_REDEF, "redefinition of name in pattern");
        }

        tdata d = {0};
        d.kind = SYM_VAL;
        d.state = STATE_KNOWN;
        d.type = pat->type;

        if (!sym_insert(&sym_s, pat->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert pattern name into symtable");
        }

        return pat;
    }
    else if (t_symbol(TOK_L_PARENTH, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_L_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected '('");
        }

        //case
        ast_t *pat = ast_new(AST_CASE_CLASS);
        pat->name = id.value.s.data;

        //check if class is defined
        tdata *cls = sym_search_global(&sym_s, pat->name);
        if (cls == NULL)
        {
            //not defined yet
            tdata ph = {0};
            ph.kind = SYM_CLASS;
            ph.state = STATE_UNKNOWN;
            ph.type = NULL;

            if (!sym_insert_global(&sym_s, pat->name, ph))
            {
                exit_error(ERR_INTERNAL, "failed to insert type into symtable");
            }
        }
        else if (cls->kind != SYM_CLASS)
        {
            exit_error(ERR_UNDEF, "name in pattern is not a case class");
        }

        n_vargs(&pat->as.class.fields);

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }

        //names in pattern, only for redefinition check (types filled by semantic)
        type_t unknown_type = { T_UNKNOWN, NULL, NULL };
        for (ast_t *f = pat->as.class.fields; f != NULL; f = f->next)
        {
            if (sym_search_block(&sym_s, f->name) != NULL)
            {
                exit_error(ERR_REDEF, "redefinition of name in pattern");
            }

            tdata d = {0};
            d.kind = SYM_VAL;
            d.state = STATE_KNOWN;
            d.type = &unknown_type;

            if (!sym_insert(&sym_s, f->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert pattern name into symtable");
            }
        }

        return pat;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected ':' or '(' in pattern");
        return NULL;
    }
}

ast_t *n_cislo(){
    token_t t;

    t = next_token();
    ast_t *lit = ast_new(AST_CASE_LITERAL);
    lit->as.literal.value = t.value;

    if (t_symbol(TOK_INT_LIT, t))
    {
        lit->type = type_create(T_INT);
    }
    else if (t_symbol(TOK_DOUBLE_LIT, t))
    {
        lit->type = type_create(T_DOUBLE);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected number after '-' in pattern");
    }

    if (lit->type == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return lit;
}

ast_t *n_vzor(){
    token_t t;

    if (t_literal(peek_token))
    {
        //case 0 literal node used as pattern
        ast_t *pat = n_literal();
        pat->kind = AST_CASE_LITERAL;
        return pat;
    }
    else if (t_symbol(TOK_UNDERSCORE, peek_token))
    {
        t = next_token();

        //case _
        return ast_new(AST_CASE_SINK);
    }
    else if (t_id(NULL, peek_token))
    {
        t = next_token();
        return n_nvzor(t);
    }
    else if (t_symbol(TOK_MINUS, peek_token))
    {
        t = next_token();

        //case -5, negative number
        ast_t *pat = n_cislo();
        if (pat->type->type_kind == T_INT)
        {
            pat->as.literal.value.i = -pat->as.literal.value.i;
        }
        else
        {
            pat->as.literal.value.d = -pat->as.literal.value.d;
        }
        return pat;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected pattern");
        return NULL;
    }
}

ast_t *n_ifvyraz(){
    token_t t;

    if (t_keyword(IF, peek_token))
    {
        t = next_token();
        if (!t_keyword(IF, t))
        {
            exit_error(ERR_SYNTAX, "expected 'if'");
        }

        return n_orvyraz();
    }
    else if (t_symbol(TOK_RIGHT_FAT__ARROW, peek_token))
    {
        // no guard
        return NULL;   
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'if' or '=>'");
        return NULL;
    }
}

ast_t *n_case(){
    token_t t;

    t = next_token();
    if (!t_keyword(CASE, t))
    {
        exit_error(ERR_SYNTAX, "expected 'case'");
    }

    //creates case node
    ast_t *c = ast_new(AST_CASE);

    //open block
    if (!sym_block_in(&sym_s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }
    c->as.case_node.pattern = n_vzor();
    c->as.case_node.guard = n_ifvyraz();

    t = next_token();
    if (!t_symbol(TOK_RIGHT_FAT__ARROW, t))
    {
        exit_error(ERR_SYNTAX, "expected '=>'");
    }

    c->as.case_node.body = n_telo_vyraz();

    //close block
    if (!sym_block_out(&sym_s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return c;
}

void n_mcase(ast_t **list){
    if (t_keyword(CASE, peek_token))
    {
        ast_append(list, n_case());
        n_mcase(list);
    }
    else if (!t_symbol(TOK_DEDENT, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'case' or end of match");
    }
}

void n_zvysok(){
    
    //left already pushed by caller
    n_metoda();
    n_norvyraz();
}

void n_zatvorka(){
    token_t t;

    if (t_symbol(TOK_R_PARENTH, peek_token))
    {
        //() unit
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        n_zvysok();
    }
    else if (t_vyraz(peek_token))
    {
        
        n_vyraz();

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }
        precedence_push(&pre_s, &pre_p, t);

        n_zvysok();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected expression or ')'");
    }
}

void n_simple_vyraz(){
    token_t t;

    if (t_symbol(TOK_L_PARENTH, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        n_zatvorka();
    }
    else if (t_literal(peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);

        n_zvysok();
    }
    else if (t_unar(peek_token))
    {
    
        n_unar();
        n_unarny();
        n_norvyraz();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected expression");
    }
}

ast_t *n_vyraz(){
    token_t t;

    //check if expression is not a nested one (for return of tree)
    bool outer = (pre_s.top != NULL && pre_s.top->symbol == id_dollar && pre_s.top->next == NULL);

    if (t_keyword(IF, peek_token))
    {
        n_ifhodnota();
    }
    else if (t_id(NULL, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);
        n_zvysok();
    }
    else if (t_vyraz_no_id_if(peek_token))
    {
        n_simple_vyraz();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected expression");
    }

    if (outer)
    {
        return end_of_exp(&pre_s, &pre_p);
    }
    
    //nested expression, result is part of the outer one
    return NULL;
}

//IF/COMMANDS

void n_ifhodnota(){
    token_t t;

    t = next_token();
    if (!t_keyword(IF, t))
    {
        exit_error(ERR_SYNTAX, "expected 'if'");
    }

    //save outer expression, if expression is built on fresh stacks
    stack save_s = pre_s;
    stack save_p = pre_p;
    precedence_init(&pre_s);
    s_postfix_init(&pre_p);

    ast_t *ifv = ast_new(AST_IF);
    ifv->as.if_node.is_expr = true;

    //condition
    ifv->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    //then branch
    ifv->as.if_node.then_node = n_vyraz();

    t = next_token();
    if (!t_keyword(ELSE, t))
    {
        exit_error(ERR_SYNTAX, "expected 'else'");
    }

    //else branch
    ifv->as.if_node.else_node = n_vyraz();

    //drop fresh $ and restore outer expression
    prec_stack_dispose(&pre_s);
    prec_stack_dispose(&pre_p);
    pre_s = save_s;
    pre_p = save_p;

    //if is one operand
    precedence_push_node(&pre_s, &pre_p, ifv);
}

ast_t *n_thenvyraz(){
    if (t_symbol(TOK_EOL, peek_token))
    {
        return n_blok();
    }
    else if (t_vyraz(peek_token))
    {
        return n_vyraz();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected block or expression after 'then'");
        return NULL;
    }
}

ast_t *n_if_valriadok(){
    token_t t;

    t = next_token();
    if (!t_keyword(IF, t))
    {
        exit_error(ERR_SYNTAX, "expected 'if'");
    }

    //creates if node
    ast_t *ifv = ast_new(AST_IF);
    //node is used as expression
    ifv->as.if_node.is_expr = true;

    ifv->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    ifv->as.if_node.then_node = n_thenvyraz();

    n_nl();

    t = next_token();
    if (!t_keyword(ELSE, t))
    {
        exit_error(ERR_SYNTAX, "expected 'else'");
    }

    ifv->as.if_node.else_node = n_telo_vyraz();

    return ifv;
}

ast_t *n_rvyraz(){
    if (t_vyraz(peek_token))
    {
        return n_vyraz();
    }
    else if (t_symbol(TOK_EOL, peek_token) || t_keyword(ELSE, peek_token) || t_symbol(TOK_SEMICOLON, peek_token))
    {
        //only return
        return NULL; 
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected return value");
        return NULL;
    }
}

ast_t *n_afterid(token_t id){
    token_t t;

    if (t_symbol(TOK_ASSIGN, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        //creates assign node
        ast_t *as = ast_new(AST_ASSIGN);
        as->name = id.value.s.data;

        //variable has to be defined
        tdata *d = sym_search(&sym_s, as->name);
        if (d == NULL)
        {
            exit_error(ERR_UNDEF, "assignment to undefined variable");
        }

        //only var can be assigned
        if (d->kind != SYM_VAR)
        {
            exit_error(ERR_CONST, "assignment to immutable variable or parameter");
        }

        as->as.ass.value = n_vyraz();
        return as;
    }
    else if (t_symbol(TOK_EOL, peek_token) || t_keyword(ELSE, peek_token) || t_symbol(TOK_L_PARENTH, peek_token) || t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_DOT, peek_token) || t_operator(peek_token))
    {
        //id at the start of expression
        precedence_push(&pre_s, &pre_p, id);
        n_zvysok();

        return end_of_exp(&pre_s, &pre_p);
    }
    else
    {
        exit_error(ERR_SYNTAX, "unexpected symbol after identifier");
        return NULL;
    }
}

void n_elsejednoduchy(ast_t *ifj){
    token_t t;

    //dangling else: else belongs to the nearest if (rule 69 has priority over 70)
    if (t_keyword(ELSE, peek_token))
    {
        t = next_token();
        if (!t_keyword(ELSE, t))
        {
            exit_error(ERR_SYNTAX, "expected 'else'");
        }

        ifj->as.if_node.else_node = n_jednoduchy();
    }
    else if (!t_symbol(TOK_EOL, peek_token) && !t_symbol(TOK_SEMICOLON, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'else', end of line or ';'");
    }
}

ast_t *n_jednoduchy(){
    token_t t;

    if (t_id(NULL, peek_token))
    {
        t = next_token();
        return n_afterid(t);
    }
    else if (t_keyword(RETURN, peek_token))
    {
        t = next_token();

        //return only inside function
        if (cur_func == NULL)
        {
            exit_error(ERR_SEM, "return outside of function");
        }

        tdata *f = sym_search_global(&sym_s, cur_func);
        if (f == NULL)
        {
            exit_error(ERR_INTERNAL, "current function missing in symtable");
        }
        f->explicit_ret = true;

        //function with return must have ret type
        if (f->state != STATE_KNOWN)
        {
            exit_error(ERR_TYPE, "return in function without explicit return type");
        }

        ast_t *e = n_rvyraz();

        //return without value only with ret type unit
        if (e == NULL && f->type->type_kind != T_UNIT)
        {
            exit_error(ERR_TYPE, "return without value in function not returning Unit");
        }

        ast_t *ret = ast_new(AST_RETURN);
        ret->as.ass.value = e;
        return ret;


    }
       else if (t_vyraz_no_id_if(peek_token))
    {
        n_simple_vyraz();
        return end_of_exp(&pre_s, &pre_p);
    }
    else if (t_keyword(IF, peek_token))
    {
        t = next_token();

        //one line if statement
        ast_t *ifn = ast_new(AST_IF);
        ifn->as.if_node.cond = n_vyraz();

        t = next_token();
        if (!t_keyword(THEN, t))
        {
            exit_error(ERR_SYNTAX, "expected 'then'");
        }

        ifn->as.if_node.then_node = n_jednoduchy();
        n_elsejednoduchy(ifn);

        return ifn;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected statement");
        return NULL;
    }
}

ast_t *n_valriadok(){
    token_t t;

    if (t_keyword(IF, peek_token))
    {
        //if with possible blocks 
        return n_if_valriadok();
    }
    else if (t_id(NULL, peek_token))
    {
        t = next_token();
        precedence_push(&pre_s, &pre_p, t);
        n_zvysok();

        ast_t *e = end_of_exp(&pre_s, &pre_p);
        return n_koniec_vyrazu(e);
    }
    else if (t_vyraz_no_id_if(peek_token))
    {
        n_simple_vyraz();

        ast_t *e = end_of_exp(&pre_s, &pre_p);
        return n_koniec_vyrazu(e);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected expression");
        return NULL;
    }
}

ast_t *n_koniec_vyrazu(ast_t *value){
    token_t t;

    if (t_keyword(MATCH, peek_token))
    {
        t = next_token();
        if (!t_keyword(MATCH, t))
        {
            exit_error(ERR_SYNTAX, "expected 'match'");
        }

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after 'match'");
        }

        t = next_token();
        if (!t_symbol(TOK_INDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected indented cases");
        }

        //creates match node
        ast_t *m = ast_new(AST_MATCH);
        m->as.match.value = value;

        ast_append(&m->as.match.cases, n_case());
        n_mcase(&m->as.match.cases);

        t = next_token();
        if (!t_symbol(TOK_DEDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected end of match");
        }

        return m;
    }
    else if (t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_SEMICOLON, peek_token))
    {
        n_koniec();
        return value;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'match', end of line or ';'");
        return NULL;
    }
}

void n_koniec(){
    token_t t;

    t = next_token();
    if (!t_symbol(TOK_EOL, t) && !t_symbol(TOK_SEMICOLON, t))
    {
        exit_error(ERR_SYNTAX, "expected end of line or ';'");
    }
}

ast_t *n_rvyrazr(){
    if (t_vyraz(peek_token))
    {
        return n_valriadok();
    }
    else if (t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_SEMICOLON, peek_token))
    {
        n_koniec();
        //only return
        return NULL;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected return value or end of line");
        return NULL;
    }
}

ast_t *n_poidriadok(token_t id){
    token_t t;

    if (t_symbol(TOK_ASSIGN, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        //creates assign node
        ast_t *as = ast_new(AST_ASSIGN);
        as->name = id.value.s.data;

        //variable has to be defined
        tdata *d = sym_search(&sym_s, as->name);
        if (d == NULL)
        {
            exit_error(ERR_UNDEF, "assignment to undefined variable");
        }

        //only var can be assigned, everything else (val, param, function, class...) = err 7
        if (d->kind != SYM_VAR)
        {
            exit_error(ERR_CONST, "assignment to immutable variable or parameter");
        }

        as->as.ass.value = n_valriadok();
        return as;
    }
    else if (t_symbol(TOK_EOL, peek_token) || t_keyword(MATCH, peek_token) || t_symbol(TOK_L_PARENTH, peek_token) || t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_DOT, peek_token) || t_operator(peek_token))
    {
        //id starts an expression
        precedence_push(&pre_s, &pre_p, id);
        n_zvysok();

        ast_t *e = end_of_exp(&pre_s, &pre_p);
        return n_koniec_vyrazu(e);
    }
    else
    {
        exit_error(ERR_SYNTAX, "unexpected symbol after identifier");
        return NULL;
    }
}

void n_elseeol(ast_t *ife){
    if (t_keyword(ELSE, peek_token))
    {
        next_token();
        ife->as.if_node.else_node = n_telo_prikaz();
    }
    else if (!t_symbol(TOK_DEDENT, peek_token) && !t_prikaz(peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'else' or next statement");
    }
}

void n_elseriadok(ast_t *ifr){
    if (t_keyword(ELSE, peek_token))
    {
        next_token();
        ifr->as.if_node.else_node = n_telo_prikaz();
    }
    else if (t_symbol(TOK_SEMICOLON, peek_token))
    {
        next_token();
    }
    else if (t_symbol(TOK_EOL, peek_token))
    {
        next_token();
        n_elseeol(ifr);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'else', end of line or ';'");
    }
}

void n_elseblock(ast_t *ifb){
    if (t_keyword(ELSE, peek_token))
    {
        next_token();
        ifb->as.if_node.else_node = n_telo_prikaz();
    }
    else if (!t_symbol(TOK_DEDENT, peek_token) && !t_prikaz(peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'else' or next statement");
    }
}

void n_ifzvysok(ast_t *ifz){
    if (t_symbol(TOK_EOL, peek_token))
    {
        ifz->as.if_node.then_node = n_blok();
        n_elseblock(ifz);
    }
    else if (t_vyraz(peek_token) || t_keyword(RETURN, peek_token))
    {
        ifz->as.if_node.then_node = n_jednoduchy();
        n_elseriadok(ifz);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected block or statement after 'then'");
    }
}

ast_t *n_ifprikaz(){
    token_t t;

    t = next_token();
    if (!t_keyword(IF, t))
    {
        exit_error(ERR_SYNTAX, "expected 'if'");
    }

    //creates if node, else is optional
    ast_t *ifp = ast_new(AST_IF);

    ifp->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    n_ifzvysok(ifp);

    return ifp;
}

//FOR 

void n_mguard(ast_t **list){
    token_t t;

    if (t_keyword(IF, peek_token))
    {
        t = next_token();

        ast_append(list, n_vyraz());

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after guard");
        }

        n_mguard(list);
    }
    else if (!t_symbol(TOK_DEDENT, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'if' or end of for header");
    }
}

void n_guard(ast_t **list){
    if (t_keyword(IF, peek_token))
    {
        next_token();

        ast_append(list, n_vyraz());
        n_guard(list);
    }
    else if (!t_keyword(DO, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'if' or 'do'");
    }
}

void n_by(ast_t *loop){
    token_t t;

    if (t_id("by", peek_token))
    {
        t = next_token();
        delete_token(&t);

        loop->as.for_loop.step = n_vyraz();
    }
    else if (!t_symbol(TOK_EOL, peek_token) && !t_keyword(IF, peek_token) && !t_keyword(DO, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected 'by', 'if' or 'do'");
    }
}

void n_range(ast_t *loop){
    token_t t;

    t = next_token();
    if (t_id("to", t))
    {
        loop->as.for_loop.inclusive = true;
    }
    //id as keyword
    else if (t_id("until", t))
    {
        loop->as.for_loop.inclusive = false;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'to' or 'until'");
    }
    delete_token(&t);

    //end of range
    loop->as.for_loop.to = n_vyraz();

    n_by(loop);
}

void n_generator(ast_t *loop){
    token_t t;

    t = next_token();
    if (!t_id(NULL, t))
    {
        exit_error(ERR_SYNTAX, "expected loop variable");
    }

    //loop variable name
    loop->name = t.value.s.data;

    t = next_token();
    if (!t_symbol(TOK_LEFT_ARROW, t))
    {
        exit_error(ERR_SYNTAX, "expected '<-'");
    }

    //start of range
    loop->as.for_loop.from = n_vyraz();

    //fills to, inclusive,step
    n_range(loop);

    //inser loop variable, range from, to, step cant see it
    if (sym_search_block(&sym_s, loop->name) != NULL)
    {
        exit_error(ERR_REDEF, "redefinition of loop variable");
    }

    tdata d = {0};
    d.kind = SYM_VAL;
    d.state = STATE_KNOWN;

    type_t int_type = { T_INT, NULL, NULL };
    d.type = &int_type;

    if (!sym_insert(&sym_s, loop->name, d))
    {
        exit_error(ERR_INTERNAL, "failed to insert loop variable into symtable");
    }
}

void n_forheader(ast_t *loop){
    token_t t;

    if (t_id(NULL, peek_token))
    {
        //fills loop
        n_generator(loop);

        //guards same line
        n_guard(&loop->as.for_loop.guards);
    }
    else if (t_symbol(TOK_EOL, peek_token))
    {
        t = next_token();

        t = next_token();
        if (!t_symbol(TOK_INDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected indented for header");
        }

        //fills loop
        n_generator(loop);

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after generator");
        }

        //guards different lines
        n_mguard(&loop->as.for_loop.guards);

        t = next_token();
        if (!t_symbol(TOK_DEDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected end of for header");
        }
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected for header");
    }
}

//BODY

ast_t *n_telo_prikaz(){
    if (t_symbol(TOK_EOL, peek_token))
    {
        return n_blok();
    }
    else if (t_prikaz(peek_token))
    {
        //also block aparently 
        ast_t *blok = ast_new(AST_BLOCK);

        if (!sym_block_in(&sym_s))
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for block");
        }

        ast_append(&blok->as.block.stmts, n_prikaz());

        if (!sym_block_out(&sym_s))
        {
            exit_error(ERR_INTERNAL, "closing block on empty symtable");
        }

        return blok;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected block or statement");
        return NULL;
    }
}

void n_mprikaz(ast_t **list){
    if (t_prikaz(peek_token))
    {
        ast_append(list, n_prikaz());
        n_mprikaz(list);
    }
    else if (!t_symbol(TOK_DEDENT, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected statement or end of block");
    }
}

ast_t *n_prikaz(){
    token_t t;

    if (t_keyword(VAL, peek_token) || t_keyword(VAR, peek_token))
    {
        t = next_token();
        //creates node for val or var
        ast_t *def;

        if (t_keyword(VAL, t))
        {
            def = ast_new(AST_VAL);
        }
        else
        {
            def = ast_new(AST_VAR);
        }

        t = next_token();
        if (!t_id(NULL, t))
        {
            exit_error(ERR_SYNTAX, "expected variable name");
        }

        def->name = t.value.s.data;
        def->type = n_type();

        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        def->as.ass.value = n_telo_vyraz();

        //skontrolovat redefiniciu
        //check redefinition in the same block
        if (sym_search_block(&sym_s, def->name) != NULL)
        {
            exit_error(ERR_REDEF, "redefinition of variable");
        }

        tdata d = {0};
        if (def->kind == AST_VAL)
        {
            d.kind = SYM_VAL;
        }
        else
        {
            d.kind = SYM_VAR;
        }
        d.state = STATE_KNOWN;

        type_t unknown_type = { T_UNKNOWN, NULL, NULL };
        if (def->type == NULL)
        {
            //no type given
            d.type = &unknown_type;
        }
        else
        {
            d.type = def->type;
        }

        if (!sym_insert(&sym_s, def->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert variable into symtable");
        }

        return def;
    }
    else if (t_keyword(WHILE, peek_token))
    {
        t = next_token();

        //creates while node
        ast_t *loop = ast_new(AST_WHILE);

        loop->as.loop.cond = n_vyraz();

        t = next_token();
        if (!t_keyword(DO, t))
        {
            exit_error(ERR_SYNTAX, "expected 'do'");
        }

        loop->as.loop.body = n_blok();
        return loop;
    }
    else if (t_keyword(FOR, peek_token))
    {
        t = next_token();

        //creates for node
        ast_t *loop = ast_new(AST_FOR);

        //new block, header variables seen in whole block 
        if (!sym_block_in(&sym_s))
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for block");
        }

        //fill loop
        n_forheader(loop);

        t = next_token();
        if (!t_keyword(DO, t))
        {
            exit_error(ERR_SYNTAX, "expected 'do'");
        }

        loop->as.for_loop.body = n_telo_prikaz();

        //close block
        if (!sym_block_out(&sym_s))
        {
            exit_error(ERR_INTERNAL, "closing block on empty symtable");
        }

        return loop;
    }
    else if (t_keyword(IF, peek_token))
    {
        return n_ifprikaz();
    }
    else if (t_id(NULL, peek_token))
    {
        t = next_token();
        return n_poidriadok(t);
    }
    else if (t_keyword(RETURN, peek_token))
    {
        t = next_token();

         //return only inside function
        if (cur_func == NULL)
        {
            exit_error(ERR_SEM, "return outside of function");
        }

        tdata *f = sym_search_global(&sym_s, cur_func);
        if (f == NULL)
        {
            exit_error(ERR_INTERNAL, "current function missing in symtable");
        }
        f->explicit_ret = true;

        //function with return must have explicit return type in its head = err 6
        if (f->state != STATE_KNOWN)
        {
            exit_error(ERR_TYPE, "return in function without explicit return type");
        }

        ast_t *e = n_rvyrazr();

        //return without value only in function with explicit Unit = err 6
        if (e == NULL && f->type->type_kind != T_UNIT)
        {
            exit_error(ERR_TYPE, "return without value in function not returning Unit");
        }

        ast_t *ret = ast_new(AST_RETURN);
        ret->as.ass.value = e;
        
        return ret;
    }
        else if (t_vyraz_no_id_if(peek_token))
    {
        n_simple_vyraz();

        ast_t *e = end_of_exp(&pre_s, &pre_p);
        return n_koniec_vyrazu(e);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected statement");
        return NULL;
    }
}

ast_t *n_blok(){
    token_t t;

    t = next_token();
    if (!t_symbol(TOK_EOL, t))
    {
        exit_error(ERR_SYNTAX, "expected new line before block");
    }

    t = next_token();
    if (!t_symbol(TOK_INDENT, t))
    {
        exit_error(ERR_SYNTAX, "expected indented block");
    }

    //creates statements list
    ast_t *blok = ast_new(AST_BLOCK);

    //symtable new block
    if (!sym_block_in(&sym_s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    //blocks cant be empty
    ast_append(&blok->as.block.stmts, n_prikaz());
    n_mprikaz(&blok->as.block.stmts);

    t = next_token();
    if (!t_symbol(TOK_DEDENT, t))
    {
        exit_error(ERR_SYNTAX, "expected end of block");
    }

    //symtable end block
    if (!sym_block_out(&sym_s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return blok;
}

ast_t *n_telo_vyraz(){
    if (t_symbol(TOK_EOL, peek_token))
    {
        return n_blok();
    }
    else if (t_vyraz(peek_token))
    {
        return n_valriadok();
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected block or expression");
        return NULL;
    }
}

//DEFINITIONS

type_t *n_type(){
    token_t t;

    if (t_symbol(TOK_COLON, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_COLON, t))
        {
            exit_error(ERR_SYNTAX, "expected ':'");
        }

        return n_union();
    }
    else if (t_symbol(TOK_ASSIGN, peek_token))
    {
        return NULL; 
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected ':' or '='");
        return NULL;
    }
}

void n_nparam(ast_t **param){
    token_t t;

    if (t_symbol(TOK_COMMA, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_COMMA, t))
        {
            exit_error(ERR_SYNTAX, "expected ',' after parameter name");
        }

        n_params(param);
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected ',' or ')'");
    }
}

type_t *n_datatypes(){
    token_t t;
    type_t *type = NULL;

    t = next_token();
    if (t_keyword(INT, t))
    {
        type = type_create(T_INT);
    }
    else if (t_keyword(DOUBLE, t))
    {
        type = type_create(T_DOUBLE);
    }
    else if (t_keyword(STRING, t))
    {
        type = type_create(T_STRING);
    }
    else if (t_keyword(UNIT, t))
    {
        type = type_create(T_UNIT);
    }
    else if (t_keyword(BOOLEAN, t))
    {
        type = type_create(T_BOOL);
    }
        else if (t_id(NULL, t))
    {
        tdata *d = sym_search_global(&sym_s, t.value.s.data);

        if (d == NULL)
        {

            tdata ph = {0};
            ph.kind = SYM_CLASS;
            ph.state = STATE_UNKNOWN;
            ph.type = NULL;

            if (!sym_insert_global(&sym_s, t.value.s.data, ph))
            {
                exit_error(ERR_INTERNAL, "failed to insert type into symtable");
            }

            type = type_create(T_CLASS);
            if (type != NULL)
            {
                type->class_name = t.value.s.data;
            }
        }
        else if (d->kind == SYM_TYPE_ALIAS)
        {
            //alias type
            type = type_copy(d->type);
            delete_token(&t);
        }
        else if (d->kind == SYM_CLASS)
        {
            //defined class or placeholder from earlier
            type = type_create(T_CLASS);
            if (type != NULL)
            {
                type->class_name = t.value.s.data;
            }
        }
        else
        {
            exit_error(ERR_UNDEF, "name is not a type");
        }
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected data type");
    }

    if (type == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return type;
}

void n_nunion(type_t *u){
    token_t t;

    if (t_symbol(TOK_OR_1, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_OR_1, t))
        {
            exit_error(ERR_SYNTAX, "expected '|'");
        }

        if (!type_append(u, n_datatypes()))
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }

        n_nunion(u);
    }
    else if (!t_symbol(TOK_EOL, peek_token) && !t_symbol(TOK_R_PARENTH, peek_token) && !t_symbol(TOK_COMMA, peek_token) && !t_symbol(TOK_ASSIGN, peek_token))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol after type");
    }
}

type_t *n_union(){
    type_t *first = n_datatypes();

    //single type, no union node needed
    if (!t_symbol(TOK_OR_1, peek_token))
    {
        n_nunion(NULL);     // eps, only checks FOLLOW
        return first;
    }

    //nemam ta rad igor :( 
    type_t *u = type_create(T_UNION);

    if (u == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }

    if (!type_append(u, first))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    
    n_nunion(u);

    return u;
}

ast_t *n_param(){
    token_t t;

    t = next_token();
    if (!t_id(NULL, t))
    {
        exit_error(ERR_SYNTAX, "expected parameter name");
    }
    //new node parameter
    ast_t *p = ast_new(AST_PARAM);
    p->name = t.value.s.data;

    t = next_token();
    if (!t_symbol(TOK_COLON, t)){
        exit_error(ERR_SYNTAX, "expected ':' after parameter name");
    }

    p->type = n_union();
    return p;
}

void n_params(ast_t **param){

    if (t_id(NULL, peek_token))
    {
        ast_append(param, n_param());
        n_nparam(param);
    }
    else if (!t_symbol(TOK_R_PARENTH, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected parameter or ')'");
    }
}

void n_deffunkcie(ast_t *funk){
    token_t t;

    t = next_token();
    if (!t_keyword(DEF, t))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    t = next_token();
    if (t_id(NULL, t))
    {
        funk->name = t.value.s.data;
    }
    else
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    t = next_token();
    if (!t_symbol(TOK_L_PARENTH,t))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    n_params(&funk->as.func.params);

    t = next_token();
    if (!t_symbol(TOK_R_PARENTH,t))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    funk->type = n_type();

    t = next_token();
    if (!t_symbol(TOK_ASSIGN,t))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    //insert to symtable
        //name was used as a type before, function is not a type
    tdata *old = sym_search_global(&sym_s, funk->name);
    if (old != NULL && old->kind == SYM_CLASS && old->state == STATE_UNKNOWN)
    {
        exit_error(ERR_UNDEF, "undefined type");
    }
    else if (sym_search_global(&sym_s, funk->name) == NULL)
    {
        tdata d = {0};
        d.kind = SYM_FUNC;

        type_t unknown_type = { T_UNKNOWN, NULL, NULL };
        if (funk->type == NULL)
        {
            //no return type
            d.type = &unknown_type;
            d.state = STATE_DEFINED;
        }
        else
        {
            //known return type
            d.type = funk->type;
            d.state = STATE_KNOWN;
        }

        for (ast_t *p = funk->as.func.params; p != NULL; p = p->next)
        {
            if (!sym_add_param(&d, p->name, p->type))
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for parameter");
            }
        }

        if (!sym_insert_global(&sym_s, funk->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert function into symtable");
        }
    }else{
        exit_error(ERR_REDEF, "redefinition of function");
    }

    //only one main in program
    if (funk->as.func.is_main)
    {
        if (has_main)
        {
            exit_error(ERR_REDEF, "redefinition of main");
        }
        has_main = true;

        //parameters in main
        if (funk->as.func.params != NULL)
        {
            exit_error(ERR_ARGS, "main function cannot have parameters");
        }

        //return type other than Unit = err 6
        if (funk->type != NULL && funk->type->type_kind != T_UNIT)
        {
            exit_error(ERR_TYPE, "main function must return Unit");
        }
    }

    //new block for parameters, body sees them as local names
    if (!sym_block_in(&sym_s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    for (ast_t *p = funk->as.func.params; p != NULL; p = p->next)
    {
        //duplicate parameter names
        if (sym_search_block(&sym_s, p->name) != NULL)
        {
            exit_error(ERR_REDEF, "duplicate parameter name");
        }

        tdata pd = {0};
        pd.kind = SYM_PARAM;
        pd.state = STATE_KNOWN;
        pd.type = p->type;

        if (!sym_insert(&sym_s, p->name, pd))
        {
            exit_error(ERR_INTERNAL, "failed to insert parameter into symtable");
        }
    }

    //return needs to know current funk
    cur_func = funk->name;

    funk->as.func.body = n_telo_vyraz();

    cur_func = NULL;

    //block end
    if (!sym_block_out(&sym_s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }
}

void n_nl(){
    if (t_symbol(TOK_EOL, peek_token))
    {
        next_token();
    }
    else if (!t_keyword(DEF, peek_token) && !t_keyword(ELSE, peek_token))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }
}

bool n_main(){
    if (t_symbol(TOK_ATMAIN, peek_token))
    {
        next_token();

        n_nl();

        return true;
    }
    else if (t_keyword(DEF, peek_token))
    {
        return false;
    }
    else
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
        return false;
    }
}

ast_t *n_def(){
    token_t t;

    if (t_keyword(DEF, peek_token) || t_symbol(TOK_ATMAIN, peek_token)){
        //creates funcktion node
        ast_t *funk = ast_new(AST_FUNC_DEF);
        //sets to main if function main
        funk->as.func.is_main = n_main();

        n_deffunkcie(funk);
        return funk;

    }else if (t_keyword(TYPE, peek_token)){

        t = next_token();
        if (!t_keyword(TYPE, t))
        {
            exit_error(ERR_SYNTAX, "expected 'type'");
        }

        t = next_token();
        if (!t_id(NULL, t))
        {
            exit_error(ERR_SYNTAX, "expected type name");
        }

        //creates type alias node, aliased type in type
        ast_t *alias = ast_new(AST_TYPE_DEF);
        alias->name = t.value.s.data;

        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        alias->type = n_union();

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after type alias");
        }

        //symtable insert
        tdata *old = sym_search_global(&sym_s, alias->name);
        if (old != NULL && old->kind == SYM_CLASS && old->state == STATE_UNKNOWN)
        {
            //used before definition becomes alias
            type_free(old->type);
            old->type = type_copy(alias->type);
            if (old->type == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }
            old->kind = SYM_TYPE_ALIAS;
            old->state = STATE_KNOWN;
        }
        else if (old != NULL)
        {
            exit_error(ERR_REDEF, "redefinition of type alias");
        }
        else
        {
            tdata d = {0};
            d.kind = SYM_TYPE_ALIAS;
            d.state = STATE_KNOWN;
            d.type = alias->type;

            if (!sym_insert_global(&sym_s, alias->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert type alias into symtable");
            }
        }

        return alias;
    }
    else if (t_keyword(CASE, peek_token))
    {
        t = next_token();
        if (!t_keyword(CASE, t))
        {
            exit_error(ERR_SYNTAX, "expected 'case'");
        }

        t = next_token();
        if (!t_keyword(CLASS, t))
        {
            exit_error(ERR_SYNTAX, "expected 'class'");
        }

        t = next_token();
        if (!t_id(NULL, t))
        {
            exit_error(ERR_SYNTAX, "expected class name");
        }

        //creates case class node
        ast_t *cls = ast_new(AST_CLASS_DEF);
        cls->name = t.value.s.data;

        t = next_token();
        if (!t_symbol(TOK_L_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected '('");
        }

        n_params(&cls->as.class_def.params);

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after case class");
        }

        //symtable insert case
        tdata *old = sym_search_global(&sym_s, cls->name);
        if (old != NULL && !(old->kind == SYM_CLASS && old->state == STATE_UNKNOWN))
        {
            exit_error(ERR_REDEF, "redefinition of case class");
        }

        tdata d = {0};
        d.kind = SYM_CLASS;
        d.state = STATE_KNOWN;

        type_t cls_type = { T_CLASS, cls->name, NULL };
        d.type = &cls_type;

        //check attribute redefinition
        for (ast_t *p = cls->as.class_def.params; p != NULL; p = p->next)
        {
            for (param_elem *e = d.params.head_param; e != NULL; e = e->next_param)
            {
                if (strcmp(e->name, p->name) == 0)
                {
                    exit_error(ERR_REDEF, "duplicate attribute name in case class");
                }
            }

            if (!sym_add_param(&d, p->name, p->type))
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for parameter");
            }
        }
        if (old == NULL)
        {
            //insert after all attributes
            if (!sym_insert_global(&sym_s, cls->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert case class into symtable");
            }
        }
        else
        {
            //fill placeholder
            old->type = type_copy(&cls_type);
            if (old->type == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }
            old->params = d.params;
            old->state = STATE_KNOWN;
        }

        return cls;
    }else{
        exit_error(ERR_SYNTAX, "unexpected symbol");
        return NULL;
    }
}

void n_mdef(ast_t *root){
    if (t_keyword(DEF, peek_token) || t_symbol(TOK_ATMAIN, peek_token) || t_keyword(TYPE, peek_token) || t_keyword(CASE, peek_token))
    {
        //appendes def to list of definitions
        ast_append(&root->as.program.defs, n_def());

        n_mdef(root);
    }
    else if (!t_symbol(TOK_EOF, peek_token))
    {
        exit_error(ERR_SYNTAX, "expected definition or end of file");
    }
}

void n_prol(){
    token_t t;

    t = next_token();
    if (!t_keyword(IMPORT, t)){
        exit_error(ERR_SYNTAX, "incorrect prolog");
    }

    t = next_token();
    if (!t_id("ifj26", t)){
        exit_error(ERR_SYNTAX, "incorrect prolog");
    }
    delete_token(&t);

    t = next_token();
    if (!t_symbol(TOK_DOT_STAR, t)){
        exit_error(ERR_SYNTAX, "incorrect prolog");
    }

    t = next_token();
    if (!t_symbol(TOK_EOL, t)){
        exit_error(ERR_SYNTAX, "expected new line after prolog");
    }
}

void n_prog(ast_t *root){
    token_t t;

    //we load first token
    t = next_token();

    n_prol();
    n_mdef(root);

    t = next_token();
    if (!t_symbol(TOK_EOF, t)){
        exit_error(ERR_SYNTAX, "expected end of file");
    }
}

int main(){
    //initialization of memory structures
    sym_init(&sym_s);
    ast_init(&prog);
    precedence_init(&pre_s);
    s_postfix_init(&pre_p);

    //inject build in functions
    sym_inject_builtins();

    //parser
    n_prog(&prog);

    //check if all UNKNOWN encountered variables funk, typr, class have been defined
    if (!sym_check_global(&sym_s))
    {
        exit_error(ERR_UNDEF, "undefined type");
    }

    if (!has_main)
    {
        exit_error(ERR_UNDEF, "missing main function");
    }

    //semantic analysis, calculates correct return types
    sem_analysis(&prog, &sym_s);

    //code gen
    generate_node(&prog);

    program_end();
    return 0;
}
