/*
Project: IFJ/IAL interpret
Author: Igor Lettrich xlettri00
*/

#include "precedence_table.h"
/*
 Precedence table
*/
char prec_table[NUM_SYMBOLS][NUM_SYMBOLS] = {
/*          +^1  -^1     *    /    +    -    <    <=   >   >=    ==   !=   (    )    i    $  */
/* +^1 */   {' ', ' ',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/* -^1 */   {' ', ' ',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/*  *  */   {'<', '<',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/*  /  */   {'<', '<',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/*  +  */   {'<', '<',  '<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/*  -  */   {'<', '<',  '<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
/*  <  */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  <= */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  >  */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  >= */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  == */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  != */   {'<', '<',  '<', '<', '<', '<', ' ', ' ', ' ', ' ', ' ', ' ', '<', '>', '<', '>'},
/*  (  */   {'<', '<',  '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', ' '},
/*  )  */   {'<', '<',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>'},
/*  i  */   {'>', '>',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>'},
/*  $  */   {'<', '<',  '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', '<', ' '}
};

Symbols token_to_symbol(token_t token){
    switch (token.name)
    {
    case TOK_L_PARENTH:
        return id_left_bracket;
    case TOK_R_PARENTH:
        return id_right_bracket;
    case TOK_EQUALS:
        return id_equal;
    case TOK_STAR:
        return id_multipy;
    case TOK_LESS:
        return id_less_than;
    case TOK_GREATER:
        return id_greater_than;
    case TOK_LESS_EQ:
        return id_less_equal;
    case TOK_GREATER_EQ:
        return id_greater_equal;
    case TOK_NOT_EQ:
        return id_not_equal;
    case TOK_PLUS:
        return id_plus;
    case TOK_MINUS:
        return id_minus;
    case TOK_DIV:
        return id_divide;
    default:
        break;
    }
    if(token.name == TOK_ID){
        return id_identifier;
    }
    return id_error;
    /*
    TO DO:
    TOK_INT_LIT, // 123
    TOK_DOUBLE_LIT, // 123e-45
    */
}

void get_precedence(stack *s, Symbols new_symbol){
    // in case of > return and PUSH ??? symbol of '>'
    // in case of < ...
    // in case of = ...
    int left_op = stack_top(s);
    int right_op = new_symbol;
    char precedence = prec_table[right_op][left_op];
    if(precedence == '>'){
        stack_push(s, yields_precednece);
    } else if(precedence == '<'){
        stack_push(s, takes_precednece);
    } else{
        stack_push(s, equal_precedence);
    }
}
// checks if symbol is operand
bool is_oprator(Symbols symbol){
    switch (symbol)
        {
        case id_multipy:
            return true;
        case id_divide:
            return true;
        case id_plus:
            return true;
        case id_minus:
            return true;
        default:
            return false;
        }
}

void proccess_expression(stack *s, stack *der_tree){
    stack_pop(s); // pop >
    // Rules
    // i --> E
    if(stack_top(s) == id_identifier){
        stack_push(der_tree, stack_top(s));
        stack_pop(s); // pop i
        stack_pop(s); // pop <
        stack_push(s, non_term); // push E
        return;
    }
    // operator rules
    if(stack_top(s) == non_term){
        stack_pop(s); // pop E
        // operator E --> E
        if(stack_top(s) == id_positive || stack_top(s) == id_negative){
            stack_push(der_tree, stack_top(s)); // push + / - on derivation tree
            stack_pop(s); // pop + / -
            stack_pop(s); // pop <
            stack_push(s, non_term); // push E
        }    
        // E operator E --> E 
        if(is_oprator(stack_top(s))){
            stack_push(der_tree, stack_top(s));
            stack_pop(s); // pop opertor
            stack_pop(s); // pop E
            stack_pop(s); // pop <
            stack_push(s, non_term); // push E
            return;
        } else{
        // call error function
        return;
        }
    } 
    // (E)
    if(stack_top(s) == id_right_bracket){
        stack_pop(s); // pop )
        stack_pop(s); // pop E
        stack_pop(s); // pop (
        stack_pop(s); // pop <
        stack_push(s, non_term); // push E on top
        return;
    }
    // else Error
    }

void precedence_init(stack *s){
    stack_init(s);
    stack_push(s, id_dollar);
}
// is this nessesary fction
void der_tree_init(stack *der_tree){
    stack_init(der_tree);
}
// main function in this
void precedence_push(stack *s,stack *der_tree, token_t token){
    //calls helper function
    Symbols new_symbol = token_to_symbol(token);
    get_precedence(s, new_symbol);
    if(stack_top(s) == yields_precednece){
        // call spracuj vyraz function
        proccess_expression(s, der_tree);
    }
}


// TO DO: is it valid to merge rules for different symbols, if rules are the same ?, if so rename NUM_SYMBOLS as NUM_RULES