#include "sym_stack.h"

// Symtable data type


// inicialize new symtable (stack and an empty tree in it)
void sym_init(tstack *s);
// insetrs new value into sym_table
void sym_insert(tnode *s, char *k, tdata d);
// 
void sym_block_in(tstack *s);
// 
void sym_block_out(tstack *s);
// 
int sym_block_depth(tstack *s);
//
tdata* sym_search(tstack *s, char *k);
// 
void sym_dispose(tstack *s);