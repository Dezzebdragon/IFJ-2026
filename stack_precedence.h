#ifndef PRECEDENCE_STACK_H
#define PRECEDENCE_STACK_H

// stack 
typedef enum {
    id_positive = 0,
    id_negative,
    id_multipy,
    id_divide,
    id_plus,
    id_minus,
    id_greater_than,
    id_greater_equal,
    id_less_than,
    id_less_equal,
    id_equal,
    id_not_equal,
    id_left_bracket,
    id_right_bracket,
    id_identifier,
    id_dollar,
    // precedence symbols
    yields_precednece,
    takes_precednece,
    equal_precedence,
    // non teminal symbol 'E'
    non_term,
    // error
    id_error
} Symbols;

typedef struct Stack_el
{
    Symbols data;
    struct Stack_el *next;
} stack_el;

typedef struct  Stack
{
    stack_el *top;
} stack;


void stack_init(stack *s);

void stack_dispose(stack *s);

void stack_push(stack *s, Symbols d);

void stack_pop(stack *s);

Symbols stack_top(stack *s);

bool stack_is_empty(stack *s);

Symbols first_term(stack *s);

#endif