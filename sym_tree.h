#include <stdbool.h>



typedef struct TData{
    // token_t token;
    // keyword_t return_val;
    // list of parameters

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
tnode* sym_tree_insert(tnode *rootPtr, char *k, tdata d);
/*
@brief finds the node with minimal key
@param *rootPtr
@return pointer onto tree with lowest key value
*/
tnode* sym_tree_min(tnode *rootPtr);