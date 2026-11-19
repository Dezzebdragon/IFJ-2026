/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include <stdio.h>
#include <stdbool.h>

//exit codes defined in specification (section 6)
typedef enum {
    ERR_OK       = 0,  // translation finished without error
    ERR_LEX      = 1,  // lexical error
    ERR_SYNTAX   = 2,  // syntax error
    ERR_UNDEF    = 3,  // undefined function/variable/type, missing @main
    ERR_REDEF    = 4,  // redefinition of function/variable/type
    ERR_ARGS     = 5,  // wrong number/type of arguments, invalid @main params
    ERR_TYPE     = 6,  // type compatibility / type inference error
    ERR_CONST    = 7,  // assignment to immutable variable or parameter
    ERR_SEM      = 10, // other semantic errors
    ERR_INTERNAL = 99  // internal compiler error (e.g. malloc failure)
} err_code_t;

// ------------------------------------------------------------------
// helper functions
// ------------------------------------------------------------------
/**
 * @brief deallocates all data structures (symtable, AST) before exit
 */
void program_end();

/**
 * @brief writes error message on stderr and exits program with given exit code
 * @param err exit code (see err_code_t)
 * @param msg error message
 */
void exit_error(err_code_t err, char *msg);

/**
 * @brief provides next token to parser, loads following token into peek_token
 * @return token that was in peek_token before the call
 */
token_t next_token();

//TERMINALS

/**
 * @brief checks if token is given keyword
 * @param k expected keyword
 * @param t checked token
 * @return true if token is keyword k
 */
bool t_keyword(keyword_t k, token_t t);

/**
 * @brief checks if token is identifier (with given name)
 * @param id expected name, NULL = any identifier
 * @param t checked token
 * @return true if token is identifier (named id)
 */
bool t_id(char *id, token_t t);

/**
 * @brief checks if token is given symbol
 * @param n expected token name
 * @param t checked token
 * @return true if token is n
 */
bool t_symbol(tok_name_t n, token_t t);

/**
 * @brief checks if token is unary operator: - !
 * @param t checked token
 * @return true if token is unary operator
 */
bool t_unar(token_t t);

/**
 * @brief checks if token is literal: BOOL INT DOUBLE STRING
 * @param t checked token
 * @return true if token is literal
 */
bool t_literal(token_t t);

/**
 * @brief checks if token is in FIRST(<vyrazNeIDIf>): ( BOOL INT DOUBLE STRING - !
 * @param t checked token
 * @return true if token can start expression that does not begin with ID / if
 */
bool t_vyraz_no_id_if(token_t t);

/**
 * @brief checks if token is in FIRST(<vyraz>): ID if ( BOOL INT DOUBLE STRING - !
 * @param t checked token
 * @return true if token can start expression
 */
bool t_vyraz(token_t t);

/**
 * @brief checks if token is in FIRST(<prikaz>): FIRST(<vyraz>) val var return while for
 * @param t checked token
 * @return true if token can start statement
 */
bool t_prikaz(token_t t);

/**
 * @brief checks if token is binary operator: * / + - < <= > >= == != && ||
 * @param t checked token
 * @return true if token is binary operator
 */
bool t_operator(token_t t);

//NONTERMINALS

/**
 * @brief <program> -> <prolog> <Mdef> EOF
 * fills root program node with definitions
 * @param root program node
 */
void n_prog(ast_t *root);

/**
 * @brief <prolog> -> import ID . * EOL
 */
void n_prol();

/**
 * @brief <Mdef> -> <def> <Mdef>
 *        <Mdef> -> e
 * appends each definition to list of definitions in root node
 * @param root program node
 */
void n_mdef(ast_t *root);

/**
 * @brief <def> -> <main> <deffunkcie>
 *        <def> -> type ID = <union> EOL
 *        <def> -> case class ID ( <params> ) EOL
 * creates a function, type alias or case class node
 * @return created definition node
 */
ast_t *n_def();

/**
 * @brief <main> -> @main <NL>
 *        <main> -> e
 * @return true if function is marked @main
 */
bool n_main();

/**
 * @brief <NL> -> EOL
 *        <NL> -> e
 */
void n_nl();

/**
 * @brief <deffunkcie> -> def ID ( <params> ) <type> = <telo/vyraz>
 * fills function node with name, params, return type and body
 * @param funk function node created by n_def
 */
void n_deffunkcie(ast_t *funk);

/**
 * @brief <union> -> <datatypes> <Nunion>
 * @return single type, or union type when '|' is used
 */
type_t *n_union();

/**
 * @brief <Nunion> -> | <datatypes> <Nunion>
 *        <Nunion> -> e
 * @param u union type the members are appended to (NULL = only FOLLOW check)
 */
void n_nunion(type_t *u);

/**
 * @brief <datatypes> -> Int
 *        <datatypes> -> Double
 *        <datatypes> -> String
 *        <datatypes> -> Unit
 *        <datatypes> -> Boolean
 *        <datatypes> -> ID
 * @return created type
 */
type_t *n_datatypes();

/**
 * @brief <type> -> : <union>
 *        <type> -> e
 * @return declared type, NULL if type is not declared (inferred)
 */
type_t *n_type();

/**
 * @brief <params> -> <param> <Nparam>
 *        <params> -> e
 * creates a parameter node and appends to list of params in parent node
 * @param param head of params list in parent node
 */
void n_params(ast_t **param);

/**
 * @brief <param> -> ID : <union>
 * creates a parameter node with name and type
 * @return created parameter node
 */
ast_t *n_param();

/**
 * @brief <Nparam> -> , <params>
 *        <Nparam> -> e
 * @param param head of params list in parent node
 */
void n_nparam(ast_t **param);

/**
 * @brief <telo/vyraz> -> <blok>
 *        <telo/vyraz> -> <hodnotaR>
 * @return block or expression node
 */
ast_t *n_telo_vyraz();

/**
 * @brief <blok> -> EOL INDENT <prikaz> <Mprikaz> DEDENT
 * creates a block node and fills it with statements
 * @return created block node
 */
ast_t *n_blok();

/**
 * @brief <Mprikaz> -> <prikaz> <Mprikaz>
 *        <Mprikaz> -> e
 * appends statement to list of statements in block node
 * @param list head of statements list in block node
 */
void n_mprikaz(ast_t **list);

/**
 * @brief <koniec> -> EOL
 *        <koniec> -> ;
 */
void n_koniec();

/**
 * @brief <prikaz> -> val ID <type> = <telo/vyraz>
 *        <prikaz> -> var ID <type> = <telo/vyraz>
 *        <prikaz> -> while <vyraz> do <blok>
 *        <prikaz> -> for <forheader> do <telo/prikaz>
 *        <prikaz> -> <ifprikaz>
 *        <prikaz> -> ID <poIDR>
 *        <prikaz> -> return <RvyrazR>
 *        <prikaz> -> <vyrazNeIDIf> <koniecV>
 * start of precedence analysis for <vyrazNeIDIf> <koniecV>
 * @return created statement node
 */
ast_t *n_prikaz();

/**
 * @brief <poIDR> -> = <hodnotaR>
 *        <poIDR> -> <zvysok> <koniecV>
 * creates an assign node, or expression statement starting with ID
 * start of precedence analysis for <zvysok>, already consumed ID is pushed as first operand
 * @param id already consumed ID token
 * @return assign or expression node
 */
ast_t *n_poidriadok(token_t id);

/**
 * @brief <RvyrazR> -> <hodnotaR>
 *        <RvyrazR> -> <koniec>
 * @return returned expression, NULL if return has no value
 */
ast_t *n_rvyrazr();

/**
 * @brief <hodnotaR> -> <ifhodnotaR>
 *        <hodnotaR> -> ID <zvysok> <koniecV>
 *        <hodnotaR> -> <vyrazNeIDIf> <koniecV>
 * value terminated by end of line / ';' (or match block)
 * start of precedence analysis for ID <zvysok> and <vyrazNeIDIf>
 * @return expression node
 */
ast_t *n_valriadok();

/**
 * @brief <koniecV> -> match EOL INDENT <case> <Mcase> DEDENT
 *        <koniecV> -> <koniec>
 * @param value already parsed expression before match
 * @return match node, or value when there is no match
 */
ast_t *n_koniec_vyrazu(ast_t *value);

/**
 * @brief <telo/prikaz> -> <blok>
 *        <telo/prikaz> -> <prikaz>
 * @return block or statement node
 */
ast_t *n_telo_prikaz();

/**
 * @brief <ifprikaz> -> if <vyraz> then <ifzvysok>
 * creates an if node, else is optional
 * @return created if node
 */
ast_t *n_ifprikaz();

/**
 * @brief <ifzvysok> -> <blok> <elseB>
 *        <ifzvysok> -> <jednoduchy> <elseR>
 * fills then and else branch of if node
 * @param ifz if node
 */
void n_ifzvysok(ast_t *ifz);

/**
 * @brief <elseB> -> else <telo/prikaz>
 *        <elseB> -> e
 * @param ifb if node
 */
void n_elseblock(ast_t *ifb);

/**
 * @brief <elseR> -> else <telo/prikaz>
 *        <elseR> -> ;
 *        <elseR> -> EOL <elseEOL>
 * @param ifr if node
 */
void n_elseriadok(ast_t *ifr);

/**
 * @brief <elseEOL> -> else <telo/prikaz>
 *        <elseEOL> -> e
 * @param ife if node
 */
void n_elseeol(ast_t *ife);

/**
 * @brief <jednoduchy> -> ID <poID>
 *        <jednoduchy> -> return <Rvyraz>
 *        <jednoduchy> -> <vyrazNeIDIf>
 *        <jednoduchy> -> if <vyraz> then <jednoduchy> <elseJ>
 * start of precedence analysis for <vyrazNeIDIf>
 * @return statement or expression node
 */
ast_t *n_jednoduchy();

/**
 * @brief <elseJ> -> else <jednoduchy>
 *        <elseJ> -> e
 * dangling else: rule 69 has priority, else belongs to the nearest if
 * @param ifj if node
 */
void n_elsejednoduchy(ast_t *ifj);

/**
 * @brief <poID> -> = <vyraz>
 *        <poID> -> <zvysok>
 * creates an assign node, or expression starting with ID
 * start of precedence analysis for <zvysok>, already consumed ID is pushed as first operand
 * @param id already consumed ID token
 * @return assign or expression node
 */
ast_t *n_afterid(token_t id);

/**
 * @brief <Rvyraz> -> <vyraz>
 *        <Rvyraz> -> e
 * @return returned expression, NULL if return has no value
 */
ast_t *n_rvyraz();

/**
 * @brief <ifhodnotaR> -> if <vyraz> then <thenV> <NL> else <telo/vyraz>
 * creates an if node used as value (is_expr)
 * @return created if node
 */
ast_t *n_if_valriadok();

/**
 * @brief <thenV> -> <blok>
 *        <thenV> -> <vyraz>
 * @return block or expression node
 */
ast_t *n_thenvyraz();

/**
 * @brief <ifhodnota> -> if <vyraz> then <vyraz> else <vyraz>
 * if used as value inside expression
 * push token to precedence analysis (if, then, else), branches are nested expressions
 */
void n_ifhodnota();

/**
 * @brief <forheader> -> <generator> <guard>
 *        <forheader> -> EOL INDENT <generator> EOL <Mguard> DEDENT
 * fills for node with generator and guards
 * @param loop for node
 */
void n_forheader(ast_t *loop);

/**
 * @brief <Mguard> -> if <vyraz> EOL <Mguard>
 *        <Mguard> -> e
 * appends guard expression to list of guards in for node
 * @param list head of guards list in for node
 */
void n_mguard(ast_t **list);

/**
 * @brief <guard> -> if <vyraz> <guard>
 *        <guard> -> e
 * appends guard expression to list of guards in for node
 * @param list head of guards list in for node
 */
void n_guard(ast_t **list);

/**
 * @brief <generator> -> ID <- <vyraz> <range>
 * fills for node with loop variable and start of range
 * @param loop for node
 */
void n_generator(ast_t *loop);

/**
 * @brief <range> -> ID <vyraz> <by>
 * fills for node with end of range and inclusive (to / until)
 * @param loop for node
 */
void n_range(ast_t *loop);

/**
 * @brief <by> -> ID <vyraz>
 *        <by> -> e
 * fills for node with step, NULL = default 1
 * @param loop for node
 */
void n_by(ast_t *loop);

/**
 * @brief <Mcase> -> <case> <Mcase>
 *        <Mcase> -> e
 * appends case node to list of cases in match node
 * @param list head of cases list in match node
 */
void n_mcase(ast_t **list);

/**
 * @brief <case> -> case <vzor> <ifvyraz> => <telo/vyraz>
 * creates a case node and fills with pattern, guard and body
 * @return created case node
 */
ast_t *n_case();

/**
 * @brief <ifvyraz> -> if <orvyraz>
 *        <ifvyraz> -> e
 * guard expression is analysed by precedence in n_orvyraz
 * @return guard expression, NULL if case has no guard
 */
ast_t *n_ifvyraz();

/**
 * @brief <vzor> -> <literal>
 *        <vzor> -> _
 *        <vzor> -> ID <Nvzor>
 *        <vzor> -> - <cislo>
 * creates a pattern node
 * @return pattern node
 */
ast_t *n_vzor();

/**
 * @brief <Nvzor> -> : <datatypes>
 *        <Nvzor> -> ( <Vargs> )
 * creates a typed or class pattern node
 * @param id already consumed ID token of <vzor>
 * @return created pattern node
 */
ast_t *n_nvzor(token_t id);

/**
 * @brief <Vargs> -> ID <NVargs>
 *        <Vargs> -> e
 * creates an ID node and appends to list of fields in class pattern node
 * @param list head of fields list in class pattern node
 */
void n_vargs(ast_t **list);

/**
 * @brief <NVargs> -> , ID <NVargs>
 *        <NVargs> -> e
 * creates an ID node and appends to list of fields in class pattern node
 * @param list head of fields list in class pattern node
 */
void n_nvargs(ast_t **list);

/**
 * @brief <cislo> -> INT
 *        <cislo> -> DOUBLE
 * @return literal pattern node (sign is applied by n_vzor)
 */
ast_t *n_cislo();

/**
 * @brief <vyraz> -> <ifhodnota>
 *        <vyraz> -> ID <zvysok>
 *        <vyraz> -> <vyrazNeIDIf>
 * start of precedence analysis when outermost (only $ on precedence stack),
 * otherwise push token to precedence analysis (nested expression)
 * @return root of expression tree when outermost, NULL when nested
 */
ast_t *n_vyraz();

/**
 * @brief <vyrazNeIDIf> -> ( <zatvorka>
 *        <vyrazNeIDIf> -> <literal> <zvysok>
 *        <vyrazNeIDIf> -> <unar> <unarny> <Norvyraz>
 * push token to precedence analysis
 */
void n_simple_vyraz();

/**
 * @brief <zatvorka> -> ) <zvysok>
 *        <zatvorka> -> <vyraz> ) <zvysok>
 * push token to precedence analysis ('(' is pushed by caller)
 */
void n_zatvorka();

/**
 * @brief <zvysok> -> <metoda> <Norvyraz>
 * push token to precedence analysis (left operand is pushed by caller)
 */
void n_zvysok();

/**
 * @brief <orvyraz> -> <unarny> <Norvyraz>
 * start of precedence analysis (case guard)
 * @return root of expression tree
 */
ast_t *n_orvyraz();

/**
 * @brief <Norvyraz> -> <operator> <unarny> <Norvyraz>
 *        <Norvyraz> -> e
 * push token to precedence analysis
 */
void n_norvyraz();

/**
 * @brief <unarny> -> <unar> <unarny>
 *        <unarny> -> <operand>
 * push token to precedence analysis
 */
void n_unarny();

/**
 * @brief <unar> -> -
 *        <unar> -> !
 * push token to precedence analysis
 */
void n_unar();

/**
 * @brief <operator> -> *, /, +, -, <, <=, >, >=, ==, !=, &&, ||
 * push token to precedence analysis
 */
void n_operator();

/**
 * @brief <operand> -> <term> <metoda>
 * push token to precedence analysis
 */
void n_operand();

/**
 * @brief <term> -> <literal>
 *        <term> -> ID
 *        <term> -> ( <Iterm> )
 * push token to precedence analysis
 */
void n_term();

/**
 * @brief <Iterm> -> <vyraz>
 *        <Iterm> -> e
 * push token to precedence analysis (nothing for unit (), ')' is pushed by n_term)
 */
void n_iterm();

/**
 * @brief <metoda> -> . ID <metoda>
 *        <metoda> -> ( <args> ) <metoda>
 *        <metoda> -> e
 * push token to precedence analysis (member access / call)
 */
void n_metoda();

/**
 * @brief <args> -> <vyraz> <Narg>
 *        <args> -> e
 * push token to precedence analysis (each argument is a nested expression)
 */
void n_args();

/**
 * @brief <Narg> -> , <vyraz> <Narg>
 *        <Narg> -> e
 * push token to precedence analysis (argument is required after ',')
 */
void n_narg();

/**
 * @brief <literal> -> BOOL
 *        <literal> -> INT
 *        <literal> -> DOUBLE
 *        <literal> -> STRING
 * creates literal node, used by n_vzor for literal patterns
 * @return literal node
 */
ast_t *n_literal();

#endif
