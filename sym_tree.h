#include <stdbool.h>
#include "sym_type.h"

// params
typedef struct Param_elem{
    char *name;
    type_t *param_type;
    struct Param_elem *next_param;
} param_elem;

typedef struct {
    param_elem *head_param; // first elem in function
    size_t num_of_params; 
} param_list;

/*
FUNCTION STATES 
typedef enum {
    FN_PENDING,
    FN_ANALYZING,
    FN_DONE
} fn_state_t;
// TO DO: need to be considered
*/

// Symbols
typedef enum {
    SYM_VAR,         
    SYM_VAL,         
    SYM_FUNC,      
    SYM_BUILTIN, 
    SYM_PARAM,
    SYM_TYPE_ALIAS,
    SYM_CLASS    
} sym_kind_t;


typedef struct TData{
    sym_kind_t kind;
    type_t *type; 
    unsigned int line; 
    unsigned int uid; // helps CodeGen with shadoving
    
    /* --- functions --- */
    param_list params;
    bool is_main; // @main
    bool explicit_ret; // for example: if there is return in the foo, it has to have explicit return type defined in the head of foo
} tdata;
//------------------------------------------------------------------------
typedef struct TNode{
    char *key; 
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