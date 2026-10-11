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

// operations
void sym_tree_init(tnode **rootPtr);

void sym_tree_dispose(tnode **rootPtr);
// recursive search
tdata* sym_tree_search(tnode *rootPtr, char *k);

tnode* sym_create_node(char *k, tdata d);

tnode* sym_insert(tnode *rootPtr, char *k, tdata d);

tnode* sym_tree_min(tnode *rootPtr);

//                      STACK
#define SMAX 15

typedef struct TStack
{
    tnode *data_arr[SMAX];
    int top;
} tstack;


void stack_init(tstack *s);

void stack_dispose(tstack *s);
// unsuccessful insert will be handled by an error function.
void stack_push(tstack* s);

void stack_pop(tstack *s);

tnode** stack_top(tstack *s);

