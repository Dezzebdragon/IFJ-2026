#include <stdbool.h>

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

typedef struct Type_t {
    type_kind_t type;
    char *class_name; // only for T_CLASS, else NULL
    struct Union_elem *members; // only for T_UNION, else NULL
} type_t;

// union_elem
typedef struct Union_elem {
    struct Type_t *union_type;
    struct Union_elem *next;
} union_elem;
 
// // type funcitons
// /*
// @brief creates basic type
// @param type of kind
// @return pointer on struct of type
// */
// type_t *type_create(type_kind_t kind);
// /*
// @brief adds union 
// @param type of kind
// @return pointer on struct of type
// */
// type_t *type_create_union(char *name);



// type_t *type_create_class();