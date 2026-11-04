/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "helper.h"

#define SAME 0
#define OUT 1
#define IN 2

/* 

bool error(int err){
    printf("ERROR %d", err);
    exit(err);
    return false;
}

bool t_eol(dll_t *l, int type){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == type){
        dll_next(l);
        return true;
    }else{
        return error(2);
    }
}

bool t_keyword(dll_t *l, keyword_t k){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == k){
        dll_next(l);
        return true;
    }else {
        return error(2);
    }
}

bool t_id(dll_t *l, char *id){
    if (dll_get_value(l).name == TOK_ID){
        if (id != NULL){
            if (strcmp(dll_get_value(l).value.s.data, id)){
                dll_next(l);
                return true;
            }else{
                return error(2);
            }
        }
        dll_next(l);
        return true;
    }else {
        return error(2);
    }
}

bool t_id(dll_t *l){
    if (dll_get_value(l).name == TOK_ID){
        dll_next(l);
        return true;
    }else {
        return error(2);
    }
}

bool t_symbol(dll_t *l, tok_name_t t){
    if (dll_get_value(l).name == t){
        dll_next(l);
        return true;
    }else {
        return error(2);
    }
}
////////////////////////////////TERMINALS






bool n_prog(dll_t *l){
    return (n_prolog(l) && n_mdef(l) && t_symbol(l, TOK_EOF));
}

bool n_prolog(dll_t *l){
    return (t_keyword(l, IMPORT) && t_id(l, "ifj26") && t_symbol(l, TOK_DOT) && t_symbol(l, TOK_STAR));
}

bool n_mdef(dll_t *l){
    if (dll_get_value(l).name == TOK_EOF){
        return true;
    }else if (dll_get_value(l).name == TOK_EOL){
        return t_eol(l, SAME) && n_def(l) && n_mdef(l);
    }else{
        return error(2);

    }
}

bool n_def(dll_t *l){
    if(dll_get_value(l).name == TOK_MAIN || dll_get_value(l).value.k == DEF){
        return n_main(l) && n_deffunkcie(l);
    }else if(dll_get_value(l).value.k == TYPE){
        return t_keyword(l, TYPE) && t_id(l, NULL) && t_symbol(l, TOK_ASSIGN) && n_union(l);
    }else if(dll_get_value(l).value.k == EXTENSION){
        return t_keyword(l, EXTENSION) && t_symbol(l, TOK_L_PARENTH) && n_param(l) && t_symbol(l, TOK_R_PARENTH) && t_eol(l, IN) && n_deffunkcie(l) && n_mdeffunkcie(l);
    }else if(dll_get_value(l).value.k == CASE){
        return t_keyword(l, CASE) && t_keyword(l, CLASS) && t_id(l, NULL) && t_symbol(l, TOK_L_PARENTH) && n_params(l) && t_symbol(l, TOK_R_PARENTH);
    }else{
        return error(2);
    }

}

bool n_main(dll_t*l){
    if (dll_get_value(l).name == TOK_MAIN)
    {
        return n_main(l) && n_eol(l);
    }else if (dll_get_value(l).value.k == DEF){
        return true;
    }
    return error(2);
}

bool n_eol(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL){
        return t_eol(l, SAME);
    } else if (dll_get_value(l).value.k == DEF || dll_get_value(l).value.k == ELSE) {
        return true;
    } else {
        return error(2);
    }
}

bool n_mdeffunkcie(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME){
        return t_eol(l, SAME) && n_deffunkcie(l) && n_mdeffunkcie(l);
    } else if (dll_get_value(l).name == TOK_EOF || (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_deffunkcie(dll_t *l){
    return (t_keyword(l, DEF) && t_id(l, NULL) && n_mparams(l) && n_type(l) && t_symbol(l, TOK_ASSIGN) && n_telo_vyraz(l));
}

bool n_mparams(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH){
        return t_symbol(l, TOK_L_PARENTH) && n_params(l) && t_symbol(l, TOK_R_PARENTH) && n_mparams(l);
    } else if (dll_get_value(l).name == TOK_ASSIGN ||
        dll_get_value(l).name == TOK_COLON) {
        return true;
    } else {
        return error(2);
    }
}

bool n_union(dll_t *l){
    return (n_datatypes(l) && n_nunion(l));
}

bool n_nunion(dll_t *l){
    if (dll_get_value(l).name == TOK_OR_1){
        return t_symbol(l, TOK_OR_1) && n_datatypes(l) && n_nunion(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        dll_get_value(l).name == TOK_ASSIGN ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        dll_get_value(l).name == TOK_R_BRACKET ||
        dll_get_value(l).name == TOK_COMMA) {
        return true;
    } else {
        return error(2);
    }
}

bool n_datatypes(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == INT){
        return t_keyword(l, INT);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DOUBLE) {
        return t_keyword(l, DOUBLE);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == STRING) {
        return t_keyword(l, STRING);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNIT) {
        return t_keyword(l, UNIT);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BOOLEAN) {
        return t_keyword(l, BOOLEAN);
    } else if (dll_get_value(l).name == TOK_ID) {
        return t_id(l, NULL);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) {
        return t_keyword(l, LIST) && t_symbol(l, TOK_L_BRACKET) && n_union(l) && t_symbol(l, TOK_R_BRACKET);
    } else if (dll_get_value(l).name == TOK_L_PARENTH) {
        return t_symbol(l, TOK_L_PARENTH) && n_list(l) && t_symbol(l, TOK_R_PARENTH) && t_symbol(l, TOK_DOUBLE_ARROW) && n_datatypes(l);
    } else {
        return error(2);
    }
}

bool n_list(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == INT) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DOUBLE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == STRING) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BOOLEAN) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNIT) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST)){
        return n_union(l) && n_nlist(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_nlist(dll_t *l){
    if (dll_get_value(l).name == TOK_COMMA){
        return t_symbol(l, TOK_COMMA) && n_union(l) && n_nlist(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_type(dll_t *l){
    if (dll_get_value(l).name == TOK_COLON){
        return t_symbol(l, TOK_COLON) && n_union(l);
    } else if (dll_get_value(l).name == TOK_ASSIGN) {
        return true;
    } else {
        return error(2);
    }
}

bool n_params(dll_t *l){
    if (dll_get_value(l).name == TOK_ID){
        return n_param(l) && n_nparam(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_param(dll_t *l){
    return (t_id(l, NULL) && t_symbol(l, TOK_COLON) && n_union(l));
}

bool n_nparam(dll_t *l){
    if (dll_get_value(l).name == TOK_COMMA){
        return t_symbol(l, TOK_COMMA) && n_params(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_telo_vyraz(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == IN){
        return n_blok(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT) {
        return n_vyraz(l);
    } else {
        return error(2);
    }
}

bool n_blok(dll_t *l){
    return (t_eol(l, IN) && n_riadok(l) && n_mriadok(l));
}

bool n_mriadok(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME){
        return t_eol(l, SAME) && n_riadok(l) && n_mriadok(l);
    } else if (dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_riadok(dll_t *l){
    return (n_prikaz(l) && n_mprikaz(l));
}

bool n_mprikaz(dll_t *l){
    if (dll_get_value(l).name == TOK_SEMICOLON){
        return t_symbol(l, TOK_SEMICOLON) && n_prikaz(l) && n_mprikaz(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_prikaz(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == VAL){
        return t_keyword(l, VAL) && t_id(l, NULL) && n_type(l) && t_symbol(l, TOK_ASSIGN) && n_telo_vyraz(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == VAR) {
        return t_keyword(l, VAR) && t_id(l, NULL) && n_type(l) && t_symbol(l, TOK_ASSIGN) && n_telo_vyraz(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == WHILE) {
        return t_keyword(l, WHILE) && n_vyraz(l) && t_keyword(l, DO) && n_blok(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FOR) {
        return n_for(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == RETURN)) {
        return n_jedenprikaz(l);
    } else {
        return error(2);
    }
}

bool n_telo_prikaz(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == IN){
        return n_blok(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == RETURN)) {
        return n_jedenprikaz(l);
    } else {
        return error(2);
    }
}

bool n_jedenprikaz(dll_t *l){
    if (dll_get_value(l).name == TOK_ID){
        //TODO conflict 55. <jedenprikaz> -> ID = <vyraz> / 57. <jedenprikaz> -> <vyraz>
        //return t_id(l, NULL) && t_symbol(l, TOK_ASSIGN) && n_vyraz(l);
        //return n_vyraz(l);
        return false;
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == RETURN) {
        return t_keyword(l, RETURN) && n_rvyraz(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT) {
        return n_vyraz(l);
    } else {
        return error(2);
    }
}

bool n_rvyraz(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        return n_vyraz(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) {
        //TODO conflict 58. <Rvyraz> -> <vyraz> / 59. <Rvyraz> -> e
        //return n_vyraz(l);
        //return true;
        return false;
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == ELSE) ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        dll_get_value(l).name == TOK_COMMA ||
        dll_get_value(l).name == TOK_SEMICOLON ||
        dll_get_value(l).name == TOK_DOUBLE_ARROW ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == THEN) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNTIL) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BY) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TO)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_if(dll_t *l){
    return (t_keyword(l, IF) && n_vyraz(l) && t_keyword(l, THEN) && n_telo_prikaz(l) && n_else(l));
}

bool n_else(dll_t *l){
    if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == ELSE)){
        //TODO conflict 61. <else> -> <EOL> else <telo/prikaz> / 62. <else> -> e
        //return n_eol(l) && t_keyword(l, ELSE) && n_telo_prikaz(l);
        //return true;
        return false;
    } else if (dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        dll_get_value(l).name == TOK_COMMA ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        dll_get_value(l).name == TOK_SEMICOLON ||
        dll_get_value(l).name == TOK_DOUBLE_ARROW ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == THEN) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNTIL) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BY) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TO)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_for(dll_t *l){
    return (t_keyword(l, FOR) && n_forheader(l) && t_keyword(l, DO) && n_telo_prikaz(l));
}

bool n_forheader(dll_t *l){
    if (dll_get_value(l).name == TOK_ID){
        return n_generator(l) && n_guard(l);
    } else if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == IN) {
        return n_forsekcia(l) && t_eol(l, SAME);
    } else {
        return error(2);
    }
}

bool n_forsekcia(dll_t *l){
    return (t_eol(l, IN) && n_generator(l) && n_mguard(l));
}

bool n_mguard(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME){
        return t_eol(l, SAME) && t_keyword(l, IF) && n_vyraz(l) && n_mguard(l);
    } else if (dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_guard(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF){
        return t_keyword(l, IF) && n_vyraz(l) && n_guard(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO) {
        return true;
    } else {
        return error(2);
    }
}

bool n_generator(dll_t *l){
    return (t_id(l, NULL) && t_symbol(l, TOK_LEFT_ARROW) && n_vyraz(l) && n_range(l));
}

bool n_range(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TO){
        return t_keyword(l, TO) && n_vyraz(l) && n_by(l);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNTIL) {
        return t_keyword(l, UNTIL) && n_vyraz(l) && n_by(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_by(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BY){
        return t_keyword(l, BY) && n_vyraz(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_vyraz(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH){
        //TODO conflict 77. <vyraz> -> ( <params> ) => <telo/vyraz> / 79. <vyraz> -> <orvyraz> <match>
        //return t_symbol(l, TOK_L_PARENTH) && n_params(l) && t_symbol(l, TOK_R_PARENTH) && t_symbol(l, TOK_DOUBLE_ARROW) && n_telo_vyraz(l);
        //return n_orvyraz(l) && n_match(l);
        return false;
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) {
        return n_if(l);
    } else if (dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT) {
        return n_orvyraz(l) && n_match(l);
    } else {
        return error(2);
    }
}

bool n_match(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == MATCH){
        return t_keyword(l, MATCH) && t_eol(l, IN) && n_case(l) && n_mcase(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == ELSE) ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        dll_get_value(l).name == TOK_COMMA ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        dll_get_value(l).name == TOK_SEMICOLON ||
        dll_get_value(l).name == TOK_DOUBLE_ARROW ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == THEN) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNTIL) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BY) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TO)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_mcase(dll_t *l){
    if (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME){
        return t_eol(l, SAME) && n_case(l) && n_mcase(l);
    } else if (dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT)) {
        return true;
    } else {
        return error(2);
    }
}

bool n_case(dll_t *l){
    return (t_keyword(l, CASE) && n_vzor(l) && n_ifvyraz(l) && t_symbol(l, TOK_DOUBLE_ARROW) && n_vyraz(l));
}

bool n_ifvyraz(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF){
        return t_keyword(l, IF) && n_vyraz(l);
    } else if (dll_get_value(l).name == TOK_DOUBLE_ARROW) {
        return true;
    } else {
        return error(2);
    }
}

bool n_vzor(dll_t *l){
    if ((dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        return n_literal(l);
    } else if (dll_get_value(l).name == TOK_UNDERSCORE) {
        return t_symbol(l, TOK_UNDERSCORE);
    } else if (dll_get_value(l).name == TOK_ID) {
        return t_id(l, NULL) && n_nvzor(l);
    } else {
        return error(2);
    }
}

bool n_nvzor(dll_t *l){
    if (dll_get_value(l).name == TOK_COLON){
        return t_symbol(l, TOK_COLON) && n_datatypes(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH) {
        return t_symbol(l, TOK_L_PARENTH) && n_vargs(l) && t_symbol(l, TOK_R_PARENTH);
    } else {
        return error(2);
    }
}

bool n_vargs(dll_t *l){
    if (dll_get_value(l).name == TOK_ID){
        return t_id(l, NULL) && n_nvargs(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_nvargs(dll_t *l){
    if (dll_get_value(l).name == TOK_COMMA){
        return t_symbol(l, TOK_COMMA) && t_id(l, NULL) && n_nvargs(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_orvyraz(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        //TODO conflict 96. <orvyraz> -> <orvyraz> <operator> <orvyraz> / 98. <orvyraz> -> <operand>
        //return n_orvyraz(l) && n_operator(l) && n_orvyraz(l);
        //return n_operand(l);
        return false;
    } else if (dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT) {
        //TODO conflict 96. <orvyraz> -> <orvyraz> <operator> <orvyraz> / 97. <orvyraz> -> <unar> <orvyraz>
        //return n_orvyraz(l) && n_operator(l) && n_orvyraz(l);
        //return n_unar(l) && n_orvyraz(l);
        return false;
    } else {
        return error(2);
    }
}

bool n_unar(dll_t *l){
    if (dll_get_value(l).name == TOK_MINUS){
        return t_symbol(l, TOK_MINUS);
    } else if (dll_get_value(l).name == TOK_NOT) {
        return t_symbol(l, TOK_NOT);
    } else {
        return error(2);
    }
}

bool n_operator(dll_t *l){
    if (dll_get_value(l).name == TOK_STAR){
        return t_symbol(l, TOK_STAR);
    } else if (dll_get_value(l).name == TOK_DIV) {
        return t_symbol(l, TOK_DIV);
    } else if (dll_get_value(l).name == TOK_PLUS) {
        return t_symbol(l, TOK_PLUS);
    } else if (dll_get_value(l).name == TOK_MINUS) {
        return t_symbol(l, TOK_MINUS);
    } else if (dll_get_value(l).name == TOK_LESS) {
        return t_symbol(l, TOK_LESS);
    } else if (dll_get_value(l).name == TOK_LESS_EQ) {
        return t_symbol(l, TOK_LESS_EQ);
    } else if (dll_get_value(l).name == TOK_GREATER) {
        return t_symbol(l, TOK_GREATER);
    } else if (dll_get_value(l).name == TOK_GREATER_EQ) {
        return t_symbol(l, TOK_GREATER_EQ);
    } else if (dll_get_value(l).name == TOK_EQUALS) {
        return t_symbol(l, TOK_EQUALS);
    } else if (dll_get_value(l).name == TOK_NOT_EQ) {
        return t_symbol(l, TOK_NOT_EQ);
    } else if (dll_get_value(l).name == TOK_CONCAT) {
        return t_symbol(l, TOK_CONCAT);
    } else if (dll_get_value(l).name == TOK_AND) {
        return t_symbol(l, TOK_AND);
    } else if (dll_get_value(l).name == TOK_OR_2) {
        return t_symbol(l, TOK_OR_2);
    } else {
        return error(2);
    }
}

bool n_operand(dll_t *l){
    return (n_term(l) && n_metoda(l));
}

bool n_term(dll_t *l){
    if ((dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        return n_literal(l);
    } else if (dll_get_value(l).name == TOK_ID) {
        return t_id(l, NULL);
    } else if (dll_get_value(l).name == TOK_L_PARENTH) {
        return t_symbol(l, TOK_L_PARENTH) && n_iterm(l) && t_symbol(l, TOK_R_PARENTH);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) {
        return t_keyword(l, LIST);
    } else {
        return error(2);
    }
}

bool n_iterm(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        return n_vyraz(l) && n_range(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_metoda(dll_t *l){
    if (dll_get_value(l).name == TOK_DOT){
        return t_symbol(l, TOK_DOT) && t_id(l, NULL) && n_metoda(l);
    } else if (dll_get_value(l).name == TOK_L_PARENTH) {
        return t_symbol(l, TOK_L_PARENTH) && n_args(l) && t_symbol(l, TOK_R_PARENTH) && n_metoda(l);
    } else if ((dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == SAME) ||
        dll_get_value(l).name == TOK_EOF ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == ELSE) ||
        (dll_get_value(l).name == TOK_EOL && dll_get_value(l).value.i == OUT) ||
        dll_get_value(l).name == TOK_R_PARENTH ||
        dll_get_value(l).name == TOK_COMMA ||
        dll_get_value(l).name == TOK_MINUS ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        dll_get_value(l).name == TOK_SEMICOLON ||
        dll_get_value(l).name == TOK_DOUBLE_ARROW ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == DO) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == THEN) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == UNTIL) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == BY) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TO) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == MATCH) ||
        dll_get_value(l).name == TOK_STAR ||
        dll_get_value(l).name == TOK_DIV ||
        dll_get_value(l).name == TOK_PLUS ||
        dll_get_value(l).name == TOK_LESS ||
        dll_get_value(l).name == TOK_LESS_EQ ||
        dll_get_value(l).name == TOK_GREATER ||
        dll_get_value(l).name == TOK_GREATER_EQ ||
        dll_get_value(l).name == TOK_EQUALS ||
        dll_get_value(l).name == TOK_NOT_EQ ||
        dll_get_value(l).name == TOK_CONCAT ||
        dll_get_value(l).name == TOK_AND ||
        dll_get_value(l).name == TOK_OR_2) {
        return true;
    } else {
        return error(2);
    }
}

bool n_args(dll_t *l){
    if (dll_get_value(l).name == TOK_L_PARENTH ||
        dll_get_value(l).name == TOK_ID ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == LIST) ||
        dll_get_value(l).name == TOK_MINUS ||
        dll_get_value(l).name == TOK_NOT ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == IF) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE) ||
        (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) ||
        dll_get_value(l).name == TOK_INT_LIT ||
        dll_get_value(l).name == TOK_DOUBLE_LIT ||
        dll_get_value(l).name == TOK_STRING_LIT){
        return n_vyraz(l) && n_narg(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_narg(dll_t *l){
    if (dll_get_value(l).name == TOK_COMMA){
        return t_symbol(l, TOK_COMMA) && n_args(l);
    } else if (dll_get_value(l).name == TOK_R_PARENTH) {
        return true;
    } else {
        return error(2);
    }
}

bool n_literal(dll_t *l){
    if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == TRUE){
        return t_keyword(l, TRUE);
    } else if (dll_get_value(l).name == TOK_KEYWORD && dll_get_value(l).value.k == FALSE) {
        return t_keyword(l, FALSE);
    } else if (dll_get_value(l).name == TOK_INT_LIT) {
        return t_symbol(l, TOK_INT_LIT);
    } else if (dll_get_value(l).name == TOK_DOUBLE_LIT) {
        return t_symbol(l, TOK_DOUBLE_LIT);
    } else if (dll_get_value(l).name == TOK_STRING_LIT) {
        return t_symbol(l, TOK_STRING_LIT);
    } else {
        return error(2);
    }
}
*/

int main(){
    

    dll_t l;
    dll_init(&l);

    while(1){
        dll_insert_first(&l, get_token());
        if (dll_get_first(&l).name == TOK_EOF){
            break;
        }
    }

    dll_last(&l);
    //n_prog(&l);

    
    while (dll_get_value(&l).name != TOK_EOF){
        printT(dll_get_value(&l));
        dll_prev(&l);
    }
    
    

    return 0;
}