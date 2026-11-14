/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "parser.h"
#include <string.h>
#include "sym_table.h"
#include "ast.h"

static token_t peek_token;
static tstack s;
static ast_t prog;

//TODO SYMTABLE name of function whose body is being parsed (NULL outside), used by return
static char *cur_func = NULL;
//TODO SYMTABLE true after @main def was parsed, checked at end of program
static bool has_main = false;

void program_end(){
    //dealocates data structs TODO
    sym_dispose(&s);
    ast_dispose(&prog);
}

void exit_error(err_code_t err, char *msg){
    program_end();
    fprintf(stderr, "Error %d: %s\n",
            err, msg);
    exit(err);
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
    }else {
        return false;
    }
}

bool t_symbol(tok_name_t n, token_t t){
    if (t.name == n){
        return true;
    }else {
        return false;
    }
}

ast_t *n_vyraz_ne_id_if(){
    //TODO precedencna
    return NULL;
}

ast_t *n_zatvorka(){
    //TODO precedencna
    return NULL;
}

ast_t *n_zvysok(ast_t *left){
    //TODO precedencna
    (void)left;
    return NULL;
}

ast_t *n_orvyraz(){
    //TODO precedencna
    return NULL;
}

ast_t *n_norvyraz(ast_t *left){
    //TODO precedencna
    (void)left;
    return NULL;
}

ast_t *n_unarny(){
    //TODO precedencna
    return NULL;
}

tok_name_t n_unar(){
    //TODO precedencna
    return TOK_ERROR;
}

tok_name_t n_operator(){
    //TODO precedencna
    return TOK_ERROR;
}

ast_t *n_operand(){
    //TODO precedencna
    return NULL;
}

ast_t *n_term(){
    //TODO precedencna
    return NULL;
}

ast_t *n_iterm(){
    //TODO precedencna
    return NULL;
}

ast_t *n_metoda(ast_t *left){
    //TODO precedencna
    (void)left;
    return NULL;
}

void n_args(ast_t **list){
    //TODO precedencna
    (void)list;
}

void n_narg(ast_t **list){
    //TODO precedencna
    (void)list;
}

ast_t *n_literal(){
    //TODO precedencna
    return NULL;
}

ast_t *n_vyraz(){
    //TODO precedencna
    return NULL;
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
        if (sym_search_block(&s, pat->name) != NULL)
        {
            exit_error(ERR_REDEF, "redefinition of name in pattern");
        }

        tdata d = {0};
        d.kind = SYM_VAL; //cannotchange
        d.state = STATE_KNOWN;
        d.type = pat->type;

        if (!sym_insert(&s, pat->name, d))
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
        tdata *cls = sym_search_global(&s, pat->name);
        if (cls == NULL || cls->kind != SYM_CLASS)
        {
            exit_error(ERR_UNDEF, "undefined case class in pattern");
        }

        n_vargs(&pat->as.class.fields);

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
        }

        //check arguments
        param_elem *attr = cls->params.head_param;
        for (ast_t *f = pat->as.class.fields; f != NULL; f = f->next)
        {
            if (attr == NULL)
            {
                exit_error(ERR_ARGS, "too many names in class pattern");
            }

            //case param redefinition
            if (sym_search_block(&s, f->name) != NULL)
            {
                exit_error(ERR_REDEF, "redefinition of name in pattern");
            }

            tdata d = {0};
            d.kind = SYM_VAL;
            d.state = STATE_KNOWN;
            d.type = attr->param_type;    //insert makes a copy

            if (!sym_insert(&s, f->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert pattern name into symtable");
            }

            attr = attr->next_param;
        }

        if (attr != NULL)
        {
            exit_error(ERR_ARGS, "too few names in class pattern");
        }

        return pat;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected ':' or '(' in pattern");
        return NULL;
    }
}

ast_t *n_vzor(){
    token_t t;

    if (t_symbol(TOK_BOOL, peek_token) || t_symbol(TOK_INT_LIT, peek_token) ||
        t_symbol(TOK_DOUBLE_LIT, peek_token) || t_symbol(TOK_STRING_LIT, peek_token))
    {
        t = next_token();

        //case 0
        ast_t *pat = ast_new(AST_CASE_LITERAL);
        pat->as.literal.value = t.value;

        if (t_symbol(TOK_BOOL, t))
        {
            pat->type = type_create(T_BOOL);
        }
        else if (t_symbol(TOK_INT_LIT, t))
        {
            pat->type = type_create(T_INT);
        }
        else if (t_symbol(TOK_DOUBLE_LIT, t))
        {
            pat->type = type_create(T_DOUBLE);
        }
        else
        {
            pat->type = type_create(T_STRING);
        }

        if (pat->type == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }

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
        return NULL;    // no guard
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
    if (!sym_block_in(&s))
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

    c->as.case_node.body = n_vyraz();

    //close block
    if (!sym_block_out(&s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return c;
}

void n_mcase(ast_t **list){
    token_t t;

    if (t_symbol(TOK_EOL, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line");
        }

        ast_append(list, n_case());
        n_mcase(list);
    }
    else if (t_symbol(TOK_DEDENT, peek_token))
    {
        return;     // eps: DEDENT stays for n_match
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected new line or end of match");
    }
}

ast_t *n_match(ast_t *value){
    token_t t;

    if (t_keyword(MATCH, peek_token))
    {
        t = next_token();
        if (!t_keyword(MATCH, t))
        {
            exit_error(ERR_SYNTAX, "expected 'match'");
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
    else
    {
        return value;   // eps: rest of expression decided by caller
    }
}

ast_t *n_ifhodnota(){
    token_t t;

    t = next_token();
    if (!t_keyword(IF, t))
    {
        exit_error(ERR_SYNTAX, "expected 'if'");
    }

    //creates if node, if is used as value
    ast_t *ifn = ast_new(AST_IF);
    ifn->as.if_node.is_expr = true;

    ifn->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    ifn->as.if_node.then_node = n_telo_vyraz();

    t = next_token();
    if (!t_keyword(ELSE, t))
    {
        exit_error(ERR_SYNTAX, "expected 'else'");
    }

    ifn->as.if_node.else_node = n_telo_vyraz();

    return ifn;
}

ast_t *n_ifuplny(){
    token_t t;

    t = next_token();
    if (!t_keyword(IF, t))
    {
        exit_error(ERR_SYNTAX, "expected 'if'");
    }

    //creates if node with mandatory else
    ast_t *ifn = ast_new(AST_IF);

    ifn->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    ifn->as.if_node.then_node = n_telo_then();

    t = next_token();
    if (!t_keyword(ELSE, t))
    {
        exit_error(ERR_SYNTAX, "expected 'else'");
    }

    ifn->as.if_node.else_node = n_telo_then();

    return ifn;
}

void n_else(ast_t *ifn){
    token_t t;

    if (t_keyword(ELSE, peek_token))
    {
        t = next_token();
        if (!t_keyword(ELSE, t))
        {
            exit_error(ERR_SYNTAX, "expected 'else'");
        }

        ifn->as.if_node.else_node = n_telo_prikaz();
    }
    else if (t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_EOL, peek_token) ||
             t_symbol(TOK_DEDENT, peek_token))
    {
        return;     // eps: no else branch, else_node stays NULL
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'else' or end of statement");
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
    ast_t *ifn = ast_new(AST_IF);

    ifn->as.if_node.cond = n_vyraz();

    t = next_token();
    if (!t_keyword(THEN, t))
    {
        exit_error(ERR_SYNTAX, "expected 'then'");
    }

    ifn->as.if_node.then_node = n_telo_then();

    n_else(ifn);

    return ifn;
}

ast_t *n_rvyraz(){
    if (t_symbol(TOK_SEMICOLON, peek_token) || t_symbol(TOK_EOL, peek_token) ||
        t_symbol(TOK_DEDENT, peek_token) || t_keyword(ELSE, peek_token))
    {
        return NULL;    // eps: return without value
    }
    else
    {
        return n_vyraz();
    }
}

ast_t *n_poid(token_t id){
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

        //must be var
        tdata *d = sym_search(&s, as->name);
        if (d == NULL)
        {
            exit_error(ERR_UNDEF, "assignment to undefined variable");
        }
        else if (d->kind == SYM_VAL || d->kind == SYM_PARAM)
        {
            //val, loop variable, pattern name, parameter
            exit_error(ERR_CONST, "assignment to immutable variable");
        }
        else if (d->kind != SYM_VAR)
        {
            //function, type alias, case class
            exit_error(ERR_SEM, "assignment to non-variable");
        }

        as->as.ass.value = n_vyraz();

        return as;
    }
    else
    {
        //ID is start of expression call, member, operators, match
        ast_t *left = ast_new(AST_ID);
        left->name = id.value.s.data;

        //check vars 
        if (!t_symbol(TOK_L_PARENTH, peek_token))
        {
            tdata *d = sym_search(&s, left->name);
            if (d == NULL)
            {
                exit_error(ERR_UNDEF, "undefined variable");
            }
        }

        return n_zvysok(left);
    }
}

ast_t *n_jednoduchy(){
    token_t t;

    if (t_id(NULL, peek_token))
    {
        t = next_token();
        return n_poid(t);
    }
    else if (t_keyword(RETURN, peek_token))
    {
        t = next_token();
        if (!t_keyword(RETURN, t))
        {
            exit_error(ERR_SYNTAX, "expected 'return'");
        }

        //creates return node, value NULL = no value
        ast_t *ret = ast_new(AST_RETURN);

        //function with return must have return type in its head
        if (cur_func == NULL)
        {
            exit_error(ERR_SEM, "return outside of function");
        }

        tdata *f = sym_search_global(&s, cur_func);
        if (f == NULL)
        {
            exit_error(ERR_INTERNAL, "current function missing in symtable");
        }
        f->explicit_ret = true;

        if (f->state != STATE_KNOWN)
        {
            exit_error(ERR_SEM, "return in function without explicit return type");
        }

        ret->as.ass.value = n_rvyraz();

        return ret;
    }
    else
    {
        return n_vyraz_ne_id_if();
    }
}

ast_t *n_jedenprikazu(){
    if (t_keyword(IF, peek_token))
    {
        return n_ifuplny();
    }
    else
    {
        return n_jednoduchy();
    }
}

ast_t *n_telo_then(){
    if (t_symbol(TOK_INDENT, peek_token))
    {
        return n_blok();
    }
    else
    {
        return n_jedenprikazu();
    }
}

ast_t *n_jedenprikaz(){
    if (t_keyword(IF, peek_token))
    {
        return n_ifprikaz();
    }
    else
    {
        return n_jednoduchy();
    }
}

ast_t *n_telo_prikaz(){
    if (t_symbol(TOK_INDENT, peek_token))
    {
        return n_blok();
    }
    else
    {
        return n_jedenprikaz();
    }
}

void n_by(ast_t *loop){
    token_t t;

    if (t_id("by", peek_token))
    {
        t = next_token();
        if (!t_id("by", t))
        {
            exit_error(ERR_SYNTAX, "expected 'by'");
        }

        loop->as.for_loop.step = n_vyraz();
    }
    else if (t_keyword(IF, peek_token) || t_keyword(DO, peek_token) ||
             t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_DEDENT, peek_token))
    {
        return;     // eps: step stays NULL = default 1
    }
    else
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
    else if (t_id("until", t))
    {
        loop->as.for_loop.inclusive = false;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'to' or 'until'");
    }

    //end of range
    loop->as.for_loop.to = n_vyraz();

    n_by(loop);
}

void n_guard(ast_t **list){
    token_t t;

    if (t_keyword(IF, peek_token))
    {
        t = next_token();
        if (!t_keyword(IF, t))
        {
            exit_error(ERR_SYNTAX, "expected 'if'");
        }

        ast_append(list, n_vyraz());
        n_guard(list);
    }
    else if (t_keyword(DO, peek_token))
    {
        return;     // eps: no more guards
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected 'if' or 'do'");
    }
}

void n_mguard(ast_t **list){
    token_t t;

    if (t_symbol(TOK_EOL, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line");
        }

        t = next_token();
        if (!t_keyword(IF, t))
        {
            exit_error(ERR_SYNTAX, "expected 'if'");
        }

        ast_append(list, n_vyraz());
        n_mguard(list);
    }
    else if (t_symbol(TOK_DEDENT, peek_token))
    {
        return;     // eps: DEDENT stays for n_forheader
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected new line or end of for header");
    }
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

    //fills to, inclusive and step
    n_range(loop);

    //insert loop variable into for block, after range from, to, step cant see
    if (sym_search_block(&s, loop->name) != NULL)
    {
        exit_error(ERR_REDEF, "redefinition of loop variable");
    }
    
    tdata d = {0};
    d.kind = SYM_VAL;
    d.state = STATE_KNOWN;

    type_t int_type = { T_INT, NULL, NULL };
    d.type = &int_type;

    if (!sym_insert(&s, loop->name, d))
    {
        exit_error(ERR_INTERNAL, "failed to insert loop variable into symtable");
    }
}

void n_forheader(ast_t *loop){
    token_t t;

    if (t_symbol(TOK_INDENT, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_INDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected indented for header");
        }

        //fills loop variable, from, to, step, inclusive
        n_generator(loop);

        //guards each on new line
        n_mguard(&loop->as.for_loop.guards);

        t = next_token();
        if (!t_symbol(TOK_DEDENT, t))
        {
            exit_error(ERR_SYNTAX, "expected end of for header");
        }

        t = next_token();
        if (!t_symbol(TOK_EOL, t))
        {
            exit_error(ERR_SYNTAX, "expected new line after for header");
        }
    }
    else if (t_id(NULL, peek_token))
    {
        //fills loop variable, from, to,
        n_generator(loop);

        //guards on the same line
        n_guard(&loop->as.for_loop.guards);
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected for header");
    }
}

ast_t *n_for(){
    token_t t;

    t = next_token();
    if (!t_keyword(FOR, t))
    {
        exit_error(ERR_SYNTAX, "expected 'for'");
    }

    //creates for node
    ast_t *loop = ast_new(AST_FOR);

    // add blok 
    if (!sym_block_in(&s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    //fills loop with from, to, step, guard
    n_forheader(loop);

    t = next_token();
    if (!t_keyword(DO, t))
    {
        exit_error(ERR_SYNTAX, "expected 'do'");
    }

    loop->as.for_loop.body = n_telo_prikaz();

    //close blok
    if (!sym_block_out(&s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return loop;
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

        //rcheck edefinition in the same block
        if (sym_search_block(&s, def->name) != NULL)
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

        if (!sym_insert(&s, def->name, d))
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
        return n_for();
    }
    else
    {
        return n_jedenprikaz();
    }
}

void n_mprikaz(ast_t **list){
    token_t t;

    if (t_symbol(TOK_SEMICOLON, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_SEMICOLON, t)){
            exit_error(ERR_SYNTAX, "expected ';'");
        }

        ast_append(list, n_prikaz());
        n_mprikaz(list);

    }
    else if (t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_DEDENT, peek_token))
    {
        return;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected ';' or end of line");
    }
}

void n_mriadok(ast_t **list){
    token_t t;

    if (t_symbol(TOK_EOL, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_EOL, t)){
            exit_error(ERR_SYNTAX, "expected new line");
        }

        n_riadok(list);
        n_mriadok(list);

    }
    else if (t_symbol(TOK_DEDENT, peek_token))
    {
        return;
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected new line or end of block");
    }
}

void n_riadok(ast_t **list){
    
    ast_append(list, n_prikaz());
    n_mprikaz(list);
}

ast_t *n_blok(){
    token_t t;

    t = next_token();
    if (!t_symbol(TOK_INDENT, t))
    {
        exit_error(ERR_SYNTAX, "expected indented block");
    }

    //creates statements list
    ast_t *blok = ast_new(AST_BLOCK);

    //symtable new block
    if (!sym_block_in(&s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    //all commands in block
    n_riadok(&blok->as.block.stmts);
    n_mriadok(&blok->as.block.stmts);

    t = next_token();
    if (!t_symbol(TOK_DEDENT, t))
    {
        exit_error(ERR_SYNTAX, "expected end of block");
    }

    //symtable end block
    if (!sym_block_out(&s))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    
    return blok;
}

ast_t *n_telo_vyraz(){
    if (t_symbol(TOK_INDENT, peek_token))
    {
        return n_blok();
    }else
    {
        return n_vyraz();
    }
}

void n_mainnl(){
    token_t t;

    if(t_symbol(TOK_EOL, peek_token)){

        t = next_token();
        if (!t_symbol(TOK_EOL, t)){
            exit_error(ERR_SYNTAX, "unexpected symbol");
        }

    }else if (t_keyword(DEF, peek_token)){
        return;
    }else{
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }
}

bool n_main(){
    token_t t;

    if (t_symbol(TOK_ATMAIN, peek_token)){

        t = next_token();
        if (!t_symbol(TOK_ATMAIN, t)){
            exit_error(ERR_SYNTAX, "unexpected symbol");
        }

        n_mainnl();

        return true;

    }else if (t_keyword(DEF, peek_token)){
        return false;
    }else{
        exit_error(ERR_SYNTAX, "unexpected symbol");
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

static void union_add(type_t *u, type_t *member){
    union_elem *e = malloc(sizeof(union_elem));
    if (e == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for union member");
    }
    e->union_type = member;
    e->next = NULL;

    union_elem **last = &u->members;
    while (*last != NULL)
    {
        last = &(*last)->next;
    }
    *last = e;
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
        //user type must be defined before use (type alias or case class)
        tdata *d = sym_search_global(&s, t.value.s.data);
        if (d == NULL || (d->kind != SYM_TYPE_ALIAS && d->kind != SYM_CLASS))
        {
            exit_error(ERR_UNDEF, "undefined type");
        }

        type = type_create(T_CLASS);
        if (type != NULL)
        {
            type->class_name = t.value.s.data;  // type takes ownership of the name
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

        union_add(u, n_datatypes());
        n_nunion(u);
    }
    else if (t_symbol(TOK_ASSIGN, peek_token) || t_symbol(TOK_EOL, peek_token) ||
             t_symbol(TOK_EOF, peek_token) || t_symbol(TOK_COMMA, peek_token) ||
             t_symbol(TOK_R_PARENTH, peek_token))
    {
        return;     // eps: end of union
    }
    else
    {
        exit_error(ERR_SYNTAX, "unexpected symbol after type");
    }
}

type_t *n_union(){
    type_t *first = n_datatypes();

    //single type, no union node needed
    if (!t_symbol(TOK_OR_1, peek_token))
    {
        return first;
    }

    type_t *u = type_create(T_UNION);

    if (u == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }

    union_add(u, first);
    n_nunion(u);
    
    return u;
}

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
        return NULL;    // no declared type, will be inferred
    }
    else
    {
        exit_error(ERR_SYNTAX, "expected ':' or '='");
        return NULL;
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
    if (sym_search_global(&s, funk->name) == NULL)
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

        if (!sym_insert_global(&s, funk->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert function into symtable");
        }
    }else{
        exit_error(ERR_REDEF, "redefinition of function");
    }

    //TODO SYMTABLE only one @main in program
    if (funk->as.func.is_main)
    {
        if (has_main)
        {
            exit_error(ERR_REDEF, "redefinition of @main");
        }
        has_main = true;
    }

    //new block for parameters, body sees them as local names
    if (!sym_block_in(&s))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    for (ast_t *p = funk->as.func.params; p != NULL; p = p->next)
    {
        //duplicate parameter names
        if (sym_search_block(&s, p->name) != NULL)
        {
            exit_error(ERR_REDEF, "duplicate parameter name");
        }

        tdata pd = {0};
        pd.kind = SYM_PARAM;
        pd.state = STATE_KNOWN;
        pd.type = p->type;

        if (!sym_insert(&s, p->name, pd))
        {
            exit_error(ERR_INTERNAL, "failed to insert parameter into symtable");
        }
    }

    //TODO SYMTABLE return in body needs to know its function
    cur_func = funk->name;

    funk->as.func.body = n_telo_vyraz();

    cur_func = NULL;

    sym_block_out(&s);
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

        //symtable insert
        if (sym_search_global(&s, alias->name) == NULL)
        {
            tdata d = {0}; //otherwise garbage
            d.kind = SYM_TYPE_ALIAS;
            d.state = STATE_KNOWN;
            d.type = alias->type;

            if (!sym_insert_global(&s, alias->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert type alias into symtable");
            }
        }else{
            exit_error(ERR_REDEF, "redefinition of alias variable");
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

        //symtable insert case
        if (sym_search_global(&s, cls->name) == NULL)
        {
            tdata d = {0};
            d.kind = SYM_CLASS;
            d.state = STATE_KNOWN;
            
            type_t cls_type = { T_CLASS, cls->name, NULL };
            d.type = &cls_type;

            for (ast_t *p = cls->as.class_def.params; p != NULL; p = p->next)
            {
                if (!sym_add_param(&d, p->name, p->type))
                {
                    exit_error(ERR_INTERNAL, "failed to allocate memory for parameter");
                }
            }
            if (!sym_insert_global(&s, cls->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert case class into symtable");
            }
            
        }else{
            exit_error(ERR_REDEF, "redefinition of case class variable");
        }

        return cls;
    }else{
        exit_error(ERR_SYNTAX, "unexpected symbol");
        return NULL;
    }
}

void n_mdef(ast_t *root){
    token_t t;

    if (t_symbol(TOK_EOL, peek_token)){

        t = next_token();
        if (!t_symbol(TOK_EOL, t)){
            exit_error(ERR_SYNTAX, "unexpected symbol");
        }

        //creates definitions list
        ast_t *new = n_def();
        //appendes def to list
        ast_append(&root->as.program.defs, new);

        n_mdef(root);
    
    }else if (t_symbol(TOK_EOF, peek_token)){
        return;
    }else{
        exit_error(ERR_SYNTAX, "unexpected symbol");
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

    t = next_token();
    if (!t_symbol(TOK_DOT_STAR, t)){
        exit_error(ERR_SYNTAX, "incorrect prolog");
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
    sym_init(&s);
    ast_init(&prog);
    
    //parser
    n_prog(&prog);

    //check if all UNKNOWN encountered variables funk, typr, class have been defined
    // if (!sym_check_global())
    // {
    //     exit_error(ERR_UNDEF, "undefined variable");
    // }
    
    //types are defined before use, so no STATE_UNKNOWN entries can be left
    if (has_main == false)
    {
        exit_error(ERR_UNDEF, "missing @main function");
    }

    //TODO semantic analysis 

    //TODO code gen

    program_end();
    return 0;
}