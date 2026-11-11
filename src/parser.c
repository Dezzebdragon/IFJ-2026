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

//TODO SYMTABLE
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

        //TODO SYMTABLE insert bound name into case scope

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

        //TODO SYMTABLE insert bound name into case scope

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
        ast_t *pat = ast_new(AST_PAT_TYPED);
        pat->name = id.value.s.data;
        pat->dtype = n_datatypes();

        //TODO SYMTABLE insert bound name into case scope

        return pat;
    }
    else if (t_symbol(TOK_L_PARENTH, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_L_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected '('");
        }

        //case Point(a, b)
        ast_t *pat = ast_new(AST_PAT_CLASS);
        pat->name = id.value.s.data;

        //TODO SYMTABLE check that name is a defined case class

        n_vargs(&pat->as.class.fields);

        t = next_token();
        if (!t_symbol(TOK_R_PARENTH, t))
        {
            exit_error(ERR_SYNTAX, "expected ')'");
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
        ast_t *pat = ast_new(AST_PAT_LITERAL);
        pat->as.literal.value = t.value;

        if (t_symbol(TOK_BOOL, t))
        {
            pat->dtype = type_create(T_BOOL);
        }
        else if (t_symbol(TOK_INT_LIT, t))
        {
            pat->dtype = type_create(T_INT);
        }
        else if (t_symbol(TOK_DOUBLE_LIT, t))
        {
            pat->dtype = type_create(T_DOUBLE);
        }
        else
        {
            pat->dtype = type_create(T_STRING);
        }

        if (pat->dtype == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }

        return pat;
    }
    else if (t_symbol(TOK_UNDERSCORE, peek_token))
    {
        t = next_token();

        //case _
        return ast_new(AST_PAT_WILDCARD);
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

    //TODO SYMTABLE open scope for names bound by pattern

    c->as.case_node.pattern = n_vzor();
    c->as.case_node.guard = n_ifvyraz();

    t = next_token();
    if (!t_symbol(TOK_RIGHT_FAT__ARROW, t))
    {
        exit_error(ERR_SYNTAX, "expected '=>'");
    }

    c->as.case_node.body = n_vyraz();

    //TODO SYMTABLE close scope of case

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
    else if (t_symbol(TOK_EOL_OUT, peek_token))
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
        if (!t_symbol(TOK_EOL_IN, t))
        {
            exit_error(ERR_SYNTAX, "expected indented cases");
        }

        //creates match node
        ast_t *m = ast_new(AST_MATCH);
        m->as.match.value = value;

        ast_append(&m->as.match.cases, n_case());
        n_mcase(&m->as.match.cases);

        t = next_token();
        if (!t_symbol(TOK_EOL_OUT, t))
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
             t_symbol(TOK_EOL_OUT, peek_token))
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
        t_symbol(TOK_EOL_OUT, peek_token) || t_keyword(ELSE, peek_token))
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

        //TODO SYMTABLE check that variable exists and is var (not val / param)

        as->as.ass.value = n_vyraz();

        return as;
    }
    else
    {
        //ID is start of expression (call, member, operators, match)
        ast_t *left = ast_new(AST_ID);
        left->name = id.value.s.data;

        //TODO SYMTABLE check that ID is defined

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

        //TODO SYMTABLE mark function as having explicit return (explicit_ret)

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
    if (t_symbol(TOK_EOL_IN, peek_token))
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
    if (t_symbol(TOK_EOL_IN, peek_token))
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
             t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_EOL_OUT, peek_token))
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
    else if (t_symbol(TOK_EOL_OUT, peek_token))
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

    //TODO SYMTABLE insert loop variable into loop scope (immutable, like val)
}

void n_forheader(ast_t *loop){
    token_t t;

    if (t_symbol(TOK_EOL_IN, peek_token))
    {
        t = next_token();
        if (!t_symbol(TOK_EOL_IN, t))
        {
            exit_error(ERR_SYNTAX, "expected indented for header");
        }

        //fills loop variable, from, to, step, inclusive
        n_generator(loop);

        //guards each on new line
        n_mguard(&loop->as.for_loop.guards);

        t = next_token();
        if (!t_symbol(TOK_EOL_OUT, t))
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

    //TODO SYMTABLE add blok 

    //fills loop with from, to, step, guard
    n_forheader(loop);

    t = next_token();
    if (!t_keyword(DO, t))
    {
        exit_error(ERR_SYNTAX, "expected 'do'");
    }

    loop->as.for_loop.body = n_telo_prikaz();

    //TODO SYMTABLE close blok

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
        def->dtype = n_type();

        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        def->as.ass.value = n_telo_vyraz();

        //TODO SYMTABLE skontrolovat redefiniciu, insert VAL / VAR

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
    else if (t_symbol(TOK_EOL, peek_token) || t_symbol(TOK_EOL_OUT, peek_token))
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
    else if (t_symbol(TOK_EOL_OUT, peek_token))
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
    if (!t_symbol(TOK_EOL_IN, t))
    {
        exit_error(ERR_SYNTAX, "expected indented block");
    }

    //creates statements list
    ast_t *blok = ast_new(AST_BLOCK);

    //TODO SYMTABLE open block

    //all commands in block
    n_riadok(&blok->as.block.stmts);
    n_mriadok(&blok->as.block.stmts);

    t = next_token();
    if (!t_symbol(TOK_EOL_OUT, t))
    {
        exit_error(ERR_SYNTAX, "expected end of block");
    }

    //TODO SYMTABLE close block

    return blok;
}

ast_t *n_telo_vyraz(){
    if (t_symbol(TOK_EOL_IN, peek_token))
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

    p->dtype = n_union();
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
        //TODO SYMTABLE check that ID is a defined type alias or case class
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
        //TODO symtable insert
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

    funk->dtype = n_type();

    t = next_token();
    if (!t_symbol(TOK_ASSIGN,t))
    {
        exit_error(ERR_SYNTAX, "unexpected symbol");
    }

    funk->as.func.body = n_telo_vyraz();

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
        // <def> -> type ID = <union>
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

        //creates type alias node, aliased type in dtype
        ast_t *alias = ast_new(AST_TYPE_DEF);
        alias->name = t.value.s.data;

        t = next_token();
        if (!t_symbol(TOK_ASSIGN, t))
        {
            exit_error(ERR_SYNTAX, "expected '='");
        }

        alias->dtype = n_union();

        //TODO SYMTABLE check redefinition, insert as SYM_TYPE_ALIAS

        return alias;
    }else if (t_keyword(CASE, peek_token)){
        // <def> -> case class ID ( <params> )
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

        //TODO SYMTABLE check redefinition, insert as SYM_CLASS with attributes (sym_add_param)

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
    if (!t_symbol(TOK_DOT, t)){
        exit_error(ERR_SYNTAX, "incorrect prolog");
    }

    t = next_token();
    if (!t_symbol(TOK_STAR, t)){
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
    sym_init(&s);
    ast_init(&prog);
    
    n_prog(&prog);

    return 0;
}
