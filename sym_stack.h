#include "sym_tree.h"

typedef struct TStackElem
{
    tnode *stack_elem_data;
    struct TStackElem *nextElem;
} tstackelem;

typedef struct TStack
{
    tstackelem *topElem;
} tstack;


/*
@brief inicializes an empty stack
@param *s
@return void
*/
void stack_init(tstack *s);
/*
@brief deletes whole stack with all sym trees in it
@param **rootPtr 
@return void
*/
void stack_dispose(tstack *s);
/*
@brief push a new empty tree onto the stack
@param stack
@return void
*/

// unsuccessful insert will be handled by an error function.

void stack_push(tstack* s);
/*
@brief pop a tree from the stack
@param stack
@return void, if stack is empty call error function
*/
void stack_pop(tstack *s);
/*
@brief returns the address of data_arr[top]
@param stack
@return returns the address of data_arr[top]
*/
tnode** stack_top(tstack *s);
/*
@brief looks across all scopes of stack in all trees, if it finds the key
@param stack, key
@return data, elsewhere returns NULL
*/
tdata* stack_search(tstack *s, char *k);
/*
@brief counts depth of stack (num of elems in it)
@param pointer on stack
@return depth of stack
*/
int stack_depth(tstack *s);