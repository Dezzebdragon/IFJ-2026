#include "symtable.h"


void sym_init(tstack *s){
    stack_init(s);
}

void sym_insert(tstack *s, char *k, tdata d){
    if(s->topElem != NULL){
        s->topElem->stack_elem_data = sym_tree_insert(s->topElem->stack_elem_data, k, d);
    } else{
        fprintf(stderr, "Error 99"); // todo error foo
    }
}

void sym_block_in(tstack *s){
    stack_push(s);
}

void sym_block_out(tstack *s){
    stack_pop(s);
}

int sym_block_depth(tstack *s){
    return stack_depth(s);
}

tdata* sym_search(tstack *s, char *k){
    return stack_search(s, k);
}

void sym_dispose(tstack *s){
    stack_dispose(s);
}