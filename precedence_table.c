/*
Project: IFJ/IAL interpret
Author: Igor Lettrich xlettri00
*/

#include "precedence_table.h"
/*
 Precedence table
*/

static token_t NO_TOKEN = {0};

static char prec_table[NUM_SYMBOLS][NUM_SYMBOLS] = {
/*            !  -^1     *    /    +    -    <    <=   >   >=    ==   !=   (    )    i    $  */
/*  !  */   {' ', ' ',  '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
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
    case TOK_NOT:
        return id_not;
    case TOK_ID:
        return id_identifier;
    case TOK_INT_LIT:
        return id_identifier;
    case TOK_DOUBLE_LIT:
        return id_identifier;
    case TOK_STRING_LIT:
        return id_identifier;
    case TOK_BOOL:
        return id_identifier;
    default:
        return id_error;
    }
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

static void process_expression(stack *s, stack *s_postfix){
    // Rules
    // i --> E
    if(stack_top_symbol(s) == id_identifier){
        stack_push(s_postfix, stack_top_symbol(s), stack_top_token(s));
        stack_pop(s); // pop i
        stack_pop(s); // pop <
        stack_push(s, non_term, NO_TOKEN); // push E
        return;
    }
    // operator rules
    if(stack_top_symbol(s) == non_term){
        stack_pop(s); // pop E
        // operator E --> E
        if(stack_top_symbol(s) == id_not || stack_top_symbol(s) == id_negative){
            if(stack_top_symbol(s) == id_not){
                stack_push(s_postfix, id_not, stack_top_token(s)); // push !E on derivation tree
            }else if(stack_top_symbol(s) == id_negative){
                stack_push(s_postfix, id_negative, stack_top_token(s)); // push -E on derivation tree
            }
            stack_pop(s); // pop ! / -
            stack_pop(s); // pop <
            stack_push(s, non_term, NO_TOKEN); // push E
            return;
        }    
        // E operator E --> E 
        if(is_oprator(stack_top_symbol(s))){
            stack_push(s_postfix, stack_top_symbol(s), stack_top_token(s));
            stack_pop(s); // pop opertor
            stack_pop(s); // pop E
            stack_pop(s); // pop <
            stack_push(s, non_term, NO_TOKEN); // push E
            return;
        } else{
        // call error function
        return;
        }
    } 
    // (E)
    if(stack_top_symbol(s) == id_right_bracket){
        stack_pop(s); // pop )
        stack_pop(s); // pop E
        stack_pop(s); // pop (
        stack_pop(s); // pop <
        stack_push(s, non_term, NO_TOKEN); // push E on top
        return;
    }
    // else Error
    }

void precedence_init(stack *s){
    stack_init(s);
    stack_push(s, id_dollar, NO_TOKEN);
}

void s_postfix_init(stack *s_postfix){
    stack_init(s_postfix);
}

static void precedence_insert(stack *s, stack *s_postfix, Symbols precedence_sign){
    // if precedence is '<'
    if(precedence_sign == yields_precednece){
        // if there is non_term (E) on top of the stack, '<' have to go under that
        if(stack_top_symbol(s) == non_term){
            stack_pop(s);
            stack_push(s, precedence_sign, NO_TOKEN);
            stack_push(s, non_term, NO_TOKEN);
        } else{
            // if there is no non_term push '<'
            stack_push(s, precedence_sign, NO_TOKEN);
        }
    // if precedence is '>' process expression
    }else if(precedence_sign == takes_precednece){
        process_expression(s, s_postfix);
    }
}

// get new symbol from parser, get precedence and process it with rule if needed
void precedence_push(stack *s, stack *s_postfix, token_t token){
    Symbols new_symbol = token_to_symbol(token);
    // '-' is unary if before it is operand (i, ')' or E) 
    if(new_symbol == id_minus){
        Symbols top = stack_top_symbol(s);
        if(top != id_identifier && top != id_right_bracket && top != non_term){
            new_symbol = id_negative;
        }
    }
    Symbols precedence = get_precedence(s, new_symbol);
    
    // reduce while theres a '>' sign on top of stack
    while(precedence == takes_precednece){
        precedence_insert(s, s_postfix, takes_precednece);   // calls for one reduction (one rule will be applied)
        precedence = get_precedence(s, new_symbol);
    }
    // push '<' after first term
    if(precedence == yields_precednece){
        precedence_insert(s, s_postfix, yields_precednece);
        // push new_symbol after '<'
        stack_push(s, new_symbol, token);
    } else if(precedence == equal_precedence){
        // '=' only push new_symbol not '=' symbol
        stack_push(s, new_symbol, token);
    } else if(precedence == id_dollar){
        // comparing $ and $ expression is processed
    }
}

ast_t *expr_to_sem_tree(stack *s_postfix){
    ast_t *expr_tree;
    
    if(s_postfix->top != NULL){
        if(is_oprator(s_postfix->top->symbol)){
            // unar operator
            if(s_postfix->top->symbol == id_not || s_postfix->top->symbol == id_negative){
                // fill up unary AST
                ast_t *unop = ast_new(AST_UNOP);
                unop->name = NULL;
                unop->as.unop.op = s_postfix->top->token.name;

                // pop operator form stack
                stack_pop(s_postfix);

                // recursive call for its operand
                unop->as.unop.operand = expr_to_sem_tree(s_postfix);
                return unop;
            } else{
                // binary operator
                ast_t *binop = ast_new(AST_BINOP);
                binop->name = NULL;
                binop->as.binop.op = s_postfix->top->token.name;

                // pop operator form stack
                stack_pop(s_postfix);
                
                // recursive call for its operand (right)
                binop->as.binop.right = expr_to_sem_tree(s_postfix);
                // recursive call for its operand (left)
                binop->as.binop.left = expr_to_sem_tree(s_postfix);
                return binop;
            }
        } else{
            // terminal / opearnd
            if(s_postfix->top->token.name == TOK_ID){
                ast_t *operand_id = ast_new(AST_ID);
                operand_id->as.literal.value = s_postfix->top->token.value;
                operand_id->name = s_postfix->top->token.value.s.data;

                // pop operand form stack
                stack_pop(s_postfix);

                return operand_id;
            } else{
                ast_t *operand_lit = ast_new(AST_LITERAL);
                operand_lit->as.literal.value = s_postfix->top->token.value;
                operand_lit->name = s_postfix->top->token.value.s.data;

                // pop operand form stack
                stack_pop(s_postfix);

                return operand_lit;
            }
        }
    }

    return NULL;
}

ast_t *end_of_exp(stack *s, stack *s_postfix){
    token_t end = {0};
    end.name = TOK_EOL;

    precedence_push(s, s_postfix, end);

     // po uspesnom spracovani je na zasobniku presne: $ E
    stack_el *top = s->top;
    if(top == NULL || top->symbol != non_term){
        return NULL;    // na vrchole nie je E -> vyraz nebol zredukovany
    }
    stack_el *below = top->next;
    if(below == NULL || below->symbol != id_dollar || below->next != NULL){
        return NULL;    // pod E nie je samotny $ -> na zasobniku zostalo nieco navyse
    }

    ast_t *tree = expr_to_sem_tree(s_postfix);

    // cely postfix musel byt spotrebovany, inak bol vyraz chybny
    if(tree == NULL || !stack_is_empty(s_postfix)){
        return NULL;
    }
    return tree;
}