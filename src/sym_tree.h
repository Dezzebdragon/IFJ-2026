/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/
#ifndef SYM_TREE_H
#define SYM_TREE_H

#include "sym_type.h"
#include <stddef.h>
#include "error.h"

/**
 * @brief One parameter of function
 */
typedef struct Param_elem{
    char *name;
    type_t *param_type;
    struct Param_elem *next_param;
} param_elem;
/**
 * @brief List of parameters in declaration order.
 */
typedef struct {
    param_elem *head_param; // first elem in function
    size_t num_of_params; 
} param_list;

/**
 * @brief How much the symbol table knows about a symbol.
 *
 * Used for functions, type aliases and case classes. Aliases and
 * case classes use only SYM_UNKNOWN and SYM_KNOWN.
 */
typedef enum {
    STATE_UNKNOWN,   /**< the symbol is known to exist, nothing else
                       (parameters, return type, aliased type, attributes) are not known yet */
    STATE_DEFINED,   /**< function only: name and parameters are known,
                       the return type is not known yet */
    STATE_KNOWN      /**< everything is known: name, parameters / attributes
                       and the (return) type */
} sym_state_t;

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
    
    /* --- functions --- */
    sym_state_t state;
    param_list params;
    bool explicit_ret; // for example: if there is return in the foo, it has to have explicit return type defined in the head of foo
} tdata;
//------------------------------------------------------------------------
typedef struct TNode{
    char *key; 
    tdata data;
    int height;
    struct TNode *l_ptr;
    struct TNode *r_ptr;
} tnode;

/**
 * @brief Initializes an empty tree.
 *
 * @param root_ptr Address of the root pointer.
 */
void sym_tree_init(tnode **root_ptr);
/**
 * @brief Recursively frees the whole tree with its values.
 *
 * @param root_ptr Address of the root pointer.
 */
void sym_tree_dispose(tnode **root_ptr);
/**
 * @brief Searches for a key in the tree.
 *
 * @param root_ptr root of the tree
 * @param k key
 * @return Pointer to the data of the found node, or NULL if the key is not in the tree.
 */
tdata* sym_tree_search(tnode *root_ptr, char *k);
/*
@brief allocates and creates new node in sym table tree, also inserts data and key into it. Sets its sons on NULL.
@param pointer on key, data
@return pointer on new node
*/
/**
 * @brief allocates and creates new node in sym table tree, also inserts data and key into it. Sets its sons on NULL.
 * 
 * @param k key
 * @param d data
 * @return Pointer to the new node, or NULL if memory allocation failed.
 */
tnode* sym_create_node(char *k, tdata d);
/*
@brief inserts data into tree with searched key
@param pointer on tree, key, data
@return if theres no data on searched key return sym_create_node
 and insters value,  if there is value on searched key returns pointer onto its node,
  also prints "Duplicite value"
*/
/**
 * @brief Inserts a symbol into the tree and rebalances it.
 *
 * If the key already exists, the original node is kept unchanged
 * and "Duplicite value" is printed to stderr.
 *
 * @param root_ptr Root of the tree.
 * @param k key
 * @param d data
 * @return New root of the tree (it may change after a rotation).
 */
tnode* sym_tree_insert(tnode *root_ptr, char *k, tdata d);
/**
 * @brief Finds the node with the smallest key.
 *
 * @param root_ptr root of the tree.
 * @return Pointer to the node with the smallest key,
 *         or NULL if the tree is empty.
 */
tnode* sym_tree_min(tnode *root_ptr);

/**
 * @brief Recursively checks if node is STATE_UNKNOWN
 * @param n Pointer to the tree node.
 * @return true if every global symbol is defined, false otherwise.
 */
bool tree_all_known(tnode *n);
#endif