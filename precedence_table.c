/*
Project: IFJ/IAL interpret
Author: Igor Lettrich xlettri00
*/

#include "precedence_table.h"
/*
 Precedence table
*/
static char prec_table[NUM_SYMBOLS][NUM_SYMBOLS] = {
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

static Symbols token_to_symbol(token_t token){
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
    case TOK_EOL:
        return id_dollar;
    case TOK_EOF:
        return id_dollar;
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

static Symbols get_precedence(stack *s, Symbols new_symbol){
    int left_op = first_term(s);
    int right_op = new_symbol;
    char precedence = prec_table[left_op][right_op];
    // in case of left and right operad are $ expression was processed
    if(left_op == id_dollar && right_op == id_dollar){
        return id_dollar;

    } else if(precedence == '<'){
        return yields_precednece;

    } else if(precedence == '>'){
        return takes_precednece;

    } else if(precedence == '='){
        return equal_precedence;
        // in case of ' ' in precedence table function returns an error symbol
    } else{
        return id_error;
    }
}
// checks if symbol is operand
static bool is_oprator(Symbols symbol){
    if(symbol <= id_not_equal){ // id_not_equal is the highest value of operators
        return true;
    } else return false;
}

static void process_expression(stack *s, stack *der_tree){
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
            return;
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

void der_tree_init(stack *der_tree){
    stack_init(der_tree);
}

static void precedence_insert(stack *s, stack *der_tree, Symbols precedence_sign){
    // if precedence is '<'
    if(precedence_sign == yields_precednece){
        // if there is non_term (E) on top of the stack, '<' have to go under that
        if(stack_top(s) == non_term){
            stack_pop(s);
            stack_push(s, precedence_sign);
            stack_push(s, non_term);
        } else{
            // if there is no non_term push '<'
            stack_push(s, precedence_sign);
        }
    // if precedence is '>' process expression
    }else if(precedence_sign == takes_precednece){
        process_expression(s, der_tree);
    }
}

// get new symbol from parser, get precedence and process it with rule if needed
void precedence_push(stack *s, stack *der_tree, token_t token){
    Symbols new_symbol = token_to_symbol(token);
    Symbols precedence = get_precedence(s, new_symbol);

    // reduce while theres a '>' sign on top of stack
    while(precedence == takes_precednece){
        precedence_insert(s, der_tree, takes_precednece);   // calls for one reduction (one rule will be applied)
        precedence = get_precedence(s, new_symbol);
    }
    // push '<' after first term
    if(precedence == yields_precednece){
        precedence_insert(s, der_tree, yields_precednece);
        // push new_symbol after '<'
        stack_push(s, new_symbol);
    } else if(precedence == equal_precedence){
        // '=' only push new_symbol not '=' symbol
        stack_push(s, new_symbol);
    } else if(precedence == id_dollar){
        // comparing $ and $ expression is processed
    }
}
