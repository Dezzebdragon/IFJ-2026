/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/
#ifndef SYM_TYPE_H
#define SYM_TYPE_H

#include <stdbool.h>
/**
 * @brief Enum of return types
 */
typedef enum {
    T_UNKNOWN, 
    T_INT,
    T_DOUBLE,
    T_STRING,
    T_UNIT,
    T_BOOL,
    T_ANY,
    T_CLASS,
    T_UNION
} type_kind_t;

/**
 * @brief Return type structure
 */
typedef struct Type_t {
    type_kind_t type_kind;
    char *class_name; // only for T_CLASS, else NULL
    struct Union_elem *members; // only for T_UNION, else NULL
} type_t;

/**
 * @brief Union of type structure
 */
typedef struct Union_elem {
    struct Type_t *union_type;
    struct Union_elem *next;
} union_elem;
/**
 * @brief Frees the type including its class name and all union members.
 * @param t Type to free (NULL is allowed and does nothing).
 */
void type_free(type_t *t);
/**
 * @brief Creates a new type of the given kind.
 * @param kind Kind of the new type.
 * @return New type with class_name and members set to NULL,
 *         or NULL if memory allocation failed.
 */
type_t *type_create(type_kind_t kind);
/**
 * @brief Creates a deep copy of the type.
 * @param t Type to copy.
 * @return New independent copy of the type, or NULL if pointer on t is NULL
 *         or memory allocation failed.
 */
type_t *type_copy(type_t *t);

/**
 * @brief adds a member type to the end of a union type.
 * @param u union type.
 * @param member Type to append.
 * @return true on success, false if u or member is NULL or allocation failed.
 */
bool type_append(type_t *u, type_t *t);

#endif