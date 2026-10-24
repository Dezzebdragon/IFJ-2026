#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>


typedef enum{
    FUNCT,
    VAR,
    CONSTANT
} symbol;

typedef struct TData{
    symbol kind;
    bool defined;
    int params;
} tdata;

typedef struct TNode{
    char *key; // what kind of key will be used
    tdata data;
    int height;
    struct TNode *lPtr;
    struct TNode *rPtr;
} tnode;

/*
@brief creates new empty vv BVS (BST)
@param *rootPtr
@return void
*/
void sym_tree_init(tnode **rootPtr);
/*
@brief deletes sym tree recursivly
@param **rootPtr
@return void
*/
void sym_tree_dispose(tnode **rootPtr);
/*
@brief does recursive PreOrder search (A, B, C) operation onto sym tree
@param **rootPtr
@return void
*/
tdata* sym_tree_search(tnode *rootPtr, char *k);
/*
@brief allocates and creates new node in sym table tree, also inserts data and key into it. Sets its sons on NULL.
@param pointer on key, data
@return pointer on new node
*/
tnode* sym_create_node(char *k, tdata d);
/*
@brief inserts data into tree with searched key
@param pointer on tree, key, data
@return if theres no data on searched key return sym_create_node
 and insters value,  if there is value on searched key returns pointer onto its node,
  also prints "Duplicite value"
*/
tnode* sym_insert(tnode *rootPtr, char *k, tdata d);
/*
@brief finds the node with minimal key
@param *rootPtr
@return pointer onto tree with lowest key value
*/
tnode* sym_tree_min(tnode *rootPtr);

//                      STACK
#define SMAX 15 

typedef struct TStack
{
    tnode *data_arr[SMAX];
    int top; // index of the top element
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

// TO DO stack should be able to realock itshelf / change from pseudo dynamic to dynamic trough pointers
// TO DO code review
// TO DO comments review
// TO DO tests