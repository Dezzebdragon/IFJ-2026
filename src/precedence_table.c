/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#include "precedence_table.h"
 #include "error.h"
 #include <stdlib.h>

 /*
 Precedence table
*/

static token_t NO_TOKEN = {0};

static char prec_table[NUM_SYMBOLS][NUM_SYMBOLS] = {
/*            !    -^1  *    /    +    -    <    <=   >    >=   ==   !=   ||   &&   .   FOO   ,    (    )    i    $   */
/*   ! */   {'<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/* -^1 */   {'<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   * */   {'<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   / */   {'<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   + */   {'<', '<', '<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   - */   {'<', '<', '<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   < */   {'<', '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*  <= */   {'<', '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   > */   {'<', '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*  >= */   {'<', '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*  == */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*  != */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*  || */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '>', '<', '<', ' ', '>', '<', '>', '<', '>'},
/*  && */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '>', '>', '<', ' ', '>', '<', '>', '<', '>'},
/*   . */   {' ', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', '<', '>'},
/* FOO */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', '=', '<', '=', '<', ' '},
/*   , */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', '=', '<', '=', '<', ' '},
/*   ( */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '<', '=', '<', ' '},
/*   ) */   {'<', '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', ' ', '>'},
/*   i */   {'>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', ' ', '>'},
/*   $ */   {'<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '<', ' ', '<', ' '}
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
    case TOK_AND:
        return id_and;
    case TOK_OR_2:
        return id_or;
    case TOK_DOT:
        return id_dot;
    case TOK_EOL:
        return id_dollar;
    case TOK_EOF:
        return id_dollar;
    case TOK_COMMA:
        return id_comma;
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
    Symbols left_op = first_term(s);
    Symbols right_op = new_symbol;
    // only terminals can be used as index to the precedence table
    if(left_op >= NUM_SYMBOLS || right_op >= NUM_SYMBOLS){
        return id_error;
    }
    // in case of left and right operad are $ expression was processed
    if(left_op == id_dollar && right_op == id_dollar){
        return id_dollar;
    }
    char precedence = prec_table[left_op][right_op];
    if(precedence == '<'){
        return yields_precednece;

    } else if(precedence == '>'){
        return takes_precednece;

    } else if(precedence == '='){
        return equal_precedence;
    }
    // in case of ' ' in precedence table function returns an error symbol
    return id_error;
}

// checks if symbol is binary operator (including ||, && and .)
static bool is_oprator(Symbols symbol){
    return symbol >= id_multipy && symbol <= id_dot;
}

static ast_t *expr_to_sem_tree(stack *s_postfix);

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * vo funkcii reduce_call() mi sprav cyklus na prijímanie parametrov funkcie pre funkcie vo výrazoch.
 * Na zásobníku je volanie v tvare < FOO( E, E, E,... ( ")" uz je popnute), pričom každý parameter je E a parametre sú od
 * seba oddelené id_comma. v cykle po kazdom parametre inkrementuj argc.
 */



// FOO ( [E (, E)*] ) --> E
// stack: < FOO E , E , E )      arguments are on the top of s_postfix in postfix form
static bool reduce_call(stack *s, stack *s_postfix){
    prec_stack_pop(s); // pop )
    int argc = 0;
    if(prec_stack_top_symbol(s) == non_term){
        for(;;){
            prec_stack_pop(s); // pop E (argument)
            argc++;
            if(prec_stack_top_symbol(s) != id_comma){
                break;
            }
            prec_stack_pop(s); // pop ,
            if(prec_stack_top_symbol(s) != non_term){
                return false; // f(a, ) 
            }
        }
    }
    if(prec_stack_top_symbol(s) != id_foo){
        return false;
    }
    token_t name = prec_stack_top_token(s);
    prec_stack_pop(s); // pop FOO
    if(prec_stack_top_symbol(s) != yields_precednece){
        return false;
    }
    prec_stack_pop(s); // pop <

    // arguments: the last one is on the top of s_postfix
    ast_t *args = NULL;
    for(int k = 0; k < argc; k++){
        ast_t *arg = expr_to_sem_tree(s_postfix);
        if(arg == NULL){
            return false;
        }
        arg->next = args; // prepend -> correct order
        args = arg;
    }
    ast_t *call = ast_new(AST_CALL);
    call->name = name.value.s.data;
    call->as.call.args = args;

    // call is now one finished operand
    prec_stack_push_node(s_postfix, id_identifier, NO_TOKEN, call);
    prec_stack_push(s, non_term, NO_TOKEN); // push E
    return true;
}

// applies one rule, returns false if no rule can be applied (syntax error)
static bool process_expression(stack *s, stack *s_postfix){
    // Rules
    // i --> E
    if(prec_stack_top_symbol(s) == id_identifier){
        // operand carries its token and possibly an already built subtree
        prec_stack_push_node(s_postfix, id_identifier, prec_stack_top_token(s), prec_stack_top_node(s));
        prec_stack_pop(s); // pop i
        if(prec_stack_top_symbol(s) != yields_precednece){
            return false;
        }
        prec_stack_pop(s); // pop <
        prec_stack_push(s, non_term, NO_TOKEN); // push E
        return true;
    }
    // operator rules
    if(prec_stack_top_symbol(s) == non_term){
        prec_stack_pop(s); // pop E
        Symbols op = prec_stack_top_symbol(s);
        // operator E --> E
        if(op == id_not || op == id_negative){
            prec_stack_push(s_postfix, op, prec_stack_top_token(s)); // push !E / -E on derivation stack
            prec_stack_pop(s); // pop ! / -
            if(prec_stack_top_symbol(s) != yields_precednece){
                return false;
            }
            prec_stack_pop(s); // pop <
            prec_stack_push(s, non_term, NO_TOKEN); // push E
            return true;
        }
        // E operator E --> E   (also E . E)
        if(is_oprator(op)){
            prec_stack_push(s_postfix, op, prec_stack_top_token(s));
            prec_stack_pop(s); // pop operator
            if(prec_stack_top_symbol(s) != non_term){
                return false;
            }
            prec_stack_pop(s); // pop E
            if(prec_stack_top_symbol(s) != yields_precednece){
                return false;
            }
            prec_stack_pop(s); // pop <
            prec_stack_push(s, non_term, NO_TOKEN); // push E
            return true;
        }
        return false;
    }
    if(prec_stack_top_symbol(s) == id_right_bracket){
        // (E)  -- below ')' is E and below E is '('
        stack_el *below = s->top->next;
        bool grouping = below != NULL && below->symbol == non_term &&
                        below->next != NULL && below->next->symbol == id_left_bracket;
        if(!grouping){
            return reduce_call(s, s_postfix); // FOO ( args )
        }
        prec_stack_pop(s); // pop )
        prec_stack_pop(s); // pop E
        prec_stack_pop(s); // pop (
        if(prec_stack_top_symbol(s) != yields_precednece){
            return false;
        }
        prec_stack_pop(s); // pop <
        prec_stack_push(s, non_term, NO_TOKEN); // push E on top
        return true;
    }
    // no rule can be applied
    return false;
}

void precedence_init(stack *s){
    prec_stack_init(s);
    prec_stack_push(s, id_dollar, NO_TOKEN);
}

void s_postfix_init(stack *s_postfix){
    prec_stack_init(s_postfix);
}

// pushes '<' right after the first terminal (under E if E is on top)
static void precedence_insert(stack *s){
    if(prec_stack_top_symbol(s) == non_term){
        prec_stack_pop(s);
        prec_stack_push(s, yields_precednece, NO_TOKEN);
        prec_stack_push(s, non_term, NO_TOKEN);
    } else{
        prec_stack_push(s, yields_precednece, NO_TOKEN);
    }
}

// true if there is an operand on the top of the stack (i, ')' or E)
static bool after_operand(stack *s){
    Symbols top = prec_stack_top_symbol(s);
    return top == id_identifier || top == id_right_bracket || top == non_term;
}

// does all reductions for new_symbol and shifts it onto the stack
// on error pushes id_error onto the stack, then all following tokens are ignored
static void precedence_process(stack *s, stack *s_postfix, Symbols new_symbol, token_t token, ast_t *node){
    Symbols precedence = get_precedence(s, new_symbol);

    // reduce while precedence is '>'
    while(precedence == takes_precednece){
        if(!process_expression(s, s_postfix)){
            prec_stack_push(s, id_error, token); // no rule can be applied
            return;
        }
        precedence = get_precedence(s, new_symbol);
    }

    if(precedence == yields_precednece){
        // push '<' after first term, then new_symbol
        precedence_insert(s);
        prec_stack_push_node(s, new_symbol, token, node);
    } else if(precedence == equal_precedence){
        // '=' only push new_symbol not '=' symbol
        prec_stack_push_node(s, new_symbol, token, node);
    } else if(precedence == id_dollar){
        // comparing $ and $ expression is processed
    } else{
        prec_stack_push(s, id_error, token); // empty cell in precedence table
    }
}

// get new symbol from parser, get precedence and process it with rule if needed
void precedence_push(stack *s, stack *s_postfix, token_t token){
    // there already was an error in this expression
    if(prec_stack_top_symbol(s) == id_error){
        delete_token(&token);
        return;
    }

    Symbols new_symbol = token_to_symbol(token);
    if(new_symbol == id_error){
        prec_stack_push(s, id_error, token); // token can not be part of an expression
        return;
    }

    // '-' is unary if before it is not operand (i, ')' or E)
    if(new_symbol == id_minus && !after_operand(s)){
        new_symbol = id_negative;
    }

    // i( --> function call: identifier on top becomes id_foo, '(' is swallowed
    if(new_symbol == id_left_bracket && prec_stack_top_symbol(s) == id_identifier &&
       prec_stack_top_token(s).name == TOK_ID){
        s->top->symbol = id_foo;
        return;
    }

    // () is unit literal: '(' is replaced by operand, '<' under it stays
    if(new_symbol == id_right_bracket && prec_stack_top_symbol(s) == id_left_bracket){
        token_t unit = prec_stack_top_token(s); // token '(' marks unit literal
        prec_stack_pop(s);
        prec_stack_push(s, id_identifier, unit);
        return;
    }

    precedence_process(s, s_postfix, new_symbol, token, NULL);
}

// pushes already built subtree (function call, method call, if expression) as an operand
void precedence_push_node(stack *s, stack *s_postfix, ast_t *node){
    if(prec_stack_top_symbol(s) == id_error){
        return;
    }
    if(node == NULL || after_operand(s)){
        prec_stack_push(s, id_error, NO_TOKEN); // operand right after operand
        return;
    }
    precedence_process(s, s_postfix, id_identifier, NO_TOKEN, node);
}

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * precedence_table.c sa operátor . redukuje na E . E a v expr_to_sem_tree ho potrebujem pri TOK_DOT zmeniť z AST_BINOP na správny uzol.
 * Napíš mi preto statickú funkciu make_member(ast_t *object, ast_t *member): ak je pravý podstrom AST_ID (napr. x.length), nech vytvorí AST_MEMBER,
 * ak je to AST_CALL (napr. x.plus(12)), ide o volanie metódy, ale ast.h sa meniť nebude a call má iba args. Príjemcu preto vlož ako prvý argument zabalený v AST_MEMBER s name == NULL, aby sa x.plus(12) dalo odlíšiť od plus(x, 12), inak vráť NULL (ako chybu).
 */


// object . member  ->  AST_MEMBER (x.length) or method call (x.plus(12))
//
// Method call x.plus(12) is stored as AST_CALL "plus" whose FIRST argument is the receiver
// wrapped in AST_MEMBER with name == NULL:
//     AST_CALL name="plus"
//       args: AST_MEMBER(name=NULL, object=x) -> 12
// AST_MEMBER without name never appears anywhere else, so plus(x, 12) and x.plus(12) differ.
static ast_t *make_member(ast_t *object, ast_t *member){
    if(member->kind == AST_ID){
        ast_t *member_node = ast_new(AST_MEMBER);
        member_node->name = member->name; // name is taken over
        member_node->as.member.object = object;
        free(member);
        return member_node;
    }
    if(member->kind == AST_CALL){
        ast_t *first = member->as.call.args;
        if(first != NULL && first->kind == AST_MEMBER && first->name == NULL){
            return NULL; // call already has receiver
        }
        ast_t *receiver = ast_new(AST_MEMBER);
        receiver->name = NULL;                  // NULL name = receiver of method call
        receiver->as.member.object = object;
        receiver->next = first;                 // receiver first, then original arguments
        member->as.call.args = receiver;
        return member;
    }
    return NULL; // after '.' there is no name or call
}

// recursively builds AST from postfix stack (top of the stack is the root)
static ast_t *expr_to_sem_tree(stack *s_postfix){
    if(s_postfix->top == NULL){
        return NULL;
    }

    Symbols symbol = s_postfix->top->symbol;
    token_t token = s_postfix->top->token;

    // unary operator
    if(symbol == id_not || symbol == id_negative){
        prec_stack_pop(s_postfix); // pop operator

        ast_t *operand = expr_to_sem_tree(s_postfix);
        if(operand == NULL){
            return NULL;
        }
        ast_t *unop = ast_new(AST_UNOP);
        unop->as.unop.op = token.name; // TOK_NOT / TOK_MINUS
        unop->as.unop.operand = operand;
        return unop;
    }

    // binary operator
    if(is_oprator(symbol)){
        prec_stack_pop(s_postfix); // pop operator

        ast_t *right = expr_to_sem_tree(s_postfix); // right operand
        ast_t *left = expr_to_sem_tree(s_postfix);  // left operand
        if(right == NULL || left == NULL){
            return NULL;
        }
        // E . E is member or method call
        if(token.name == TOK_DOT){
            return make_member(left, right);
        }
        ast_t *binop = ast_new(AST_BINOP);
        binop->as.binop.op = token.name;
        binop->as.binop.left = left;
        binop->as.binop.right = right;
        return binop;
    }

    // operand
    ast_t *ready = s_postfix->top->node;
    prec_stack_pop(s_postfix); // pop operand

    // already built subtree from parser (function call, if expression)
    if(ready != NULL){
        return ready;
    }
    // identifier
    if(token.name == TOK_ID){
        ast_t *operand_id = ast_new(AST_ID);
        operand_id->name = token.value.s.data;
        return operand_id;
    }
    // literal (name stays NULL)
    ast_t *operand_lit = ast_new(AST_LITERAL);
    type_kind_t kind;
    switch(token.name){
    case TOK_L_PARENTH:  kind = T_UNIT;   break; // unit ()
    case TOK_INT_LIT:    kind = T_INT;    break;
    case TOK_DOUBLE_LIT: kind = T_DOUBLE; break;
    case TOK_STRING_LIT: kind = T_STRING; break;
    case TOK_BOOL:       kind = T_BOOL;   break;
    default:
        exit_error(ERR_INTERNAL, "unexpected operand in expression");
        return NULL;
    }
    if(kind != T_UNIT){
        operand_lit->as.literal.value = token.value; // .i / .d / .s / bool
    }
    operand_lit->type = type_create(kind);
    if(operand_lit->type == NULL){
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return operand_lit;
}

ast_t *end_of_exp(stack *s, stack *s_postfix){
    token_t end = {0};
    end.name = TOK_EOL;

    precedence_push(s, s_postfix, end);

    // after processed expresion stack shlud look like this: $ E
    stack_el *top = s->top;
    if(top == NULL || top->symbol != non_term){
        exit_error(ERR_SYNTAX, "invalid expression");
    }
    stack_el *below = top->next;
    if(below == NULL || below->symbol != id_dollar || below->next != NULL){
        exit_error(ERR_SYNTAX, "invalid expression");
    }

    ast_t *tree = expr_to_sem_tree(s_postfix);

    // postfix stack have to be empty ater expr_to_sem_tree(s_postfix)
    if(tree == NULL || !prec_stack_is_empty(s_postfix)){
        exit_error(ERR_SYNTAX, "invalid expression");
    }

    prec_stack_pop(s);
    return tree;
}
