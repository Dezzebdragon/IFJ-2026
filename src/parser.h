/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#ifndef PARSER_H
#define PARSER_H

#include "list.h"
#include "ast.h"
#include <stdio.h>
#include <stdbool.h>

typedef enum eol_rule_t {
    EOL_FORBIDDEN,
    EOL_OPTIONAL,
    EOL_REQUIRED
} eol_rule_t;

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
 * @brief prints token (name, value, position) on stderr, used for debugging
 * @param t token to be printed
 */
void printT(token_t t);

/**
 * @brief provides next token to parser, loads following token into peek_token
 * @return token that was in peek_token before the call
 */
token_t next_token();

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

// ------------------------------------------------------------------
// program and definitions
// ------------------------------------------------------------------

/**
 * @brief <program> -> <prolog> <Mdef> EOF
 * fills root program node with definitions
 * @param root program node
 */
void n_prog(ast_t *root);

/**
 * @brief <prolog> -> import ID . *
 */
void n_prol();

/**
 * @brief <Mdef> -> EOL <def> <Mdef>
 *        <Mdef> -> e
 * appends each definition to list of definitions in root node
 * @param root program node
 */
void n_mdef(ast_t *root);

/**
 * @brief <def> -> <main> <deffunkcie>
 *        <def> -> type ID = <union>
 *        <def> -> case class ID ( <params> )
 * creates a function, type alias or case class node
 * @return created definition node
 */
ast_t *n_def();

/**
 * @brief <main> -> @main <mainNL>
 *        <main> -> e
 * @return true if function is marked @main
 */
bool n_main();

/**
 * @brief <mainNL> -> EOL
 *        <mainNL> -> e
 */
void n_mainnl();

/**
 * @brief <deffunkcie> -> def ID ( <params> ) <type> = <telo/vyraz>
 * fills function node with name, params, return type and body
 * @param funk function node created by n_def
 */
void n_deffunkcie(ast_t *funk);

// ------------------------------------------------------------------
// types
// ------------------------------------------------------------------

/**
 * @brief <union> -> <datatypes> <Nunion>
 * @return single type, or union type when '|' is used
 */
type_t *n_union();

/**
 * @brief <Nunion> -> | <datatypes> <Nunion>
 *        <Nunion> -> e
 * @param u union type the members are appended to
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

// ------------------------------------------------------------------
// parameters
// ------------------------------------------------------------------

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

// ------------------------------------------------------------------
// blocks and statements
// ------------------------------------------------------------------

/**
 * @brief <telo/vyraz> -> <blok>
 *        <telo/vyraz> -> <vyraz>
 * @return block or expression node
 */
ast_t *n_telo_vyraz();

/**
 * @brief <blok> -> INDENT <riadok> <Mriadok> DEDENT
 * creates a block node and fills it with statements
 * @return created block node
 */
ast_t *n_blok();

/**
 * @brief <Mriadok> -> EOL <riadok> <Mriadok>
 *        <Mriadok> -> e
 * @param list head of statements list in block node
 */
void n_mriadok(ast_t **list);

/**
 * @brief <riadok> -> <prikaz> <Mprikaz>
 * appends statements of line to list of statements in block node
 * @param list head of statements list in block node
 */
void n_riadok(ast_t **list);

/**
 * @brief <Mprikaz> -> ; <prikaz> <Mprikaz>
 *        <Mprikaz> -> e
 * appends statement to list of statements in block node
 * @param list head of statements list in block node
 */
void n_mprikaz(ast_t **list);

/**
 * @brief <prikaz> -> val ID <type> = <telo/vyraz>
 *        <prikaz> -> var ID <type> = <telo/vyraz>
 *        <prikaz> -> while <vyraz> do <blok>
 *        <prikaz> -> <for>
 *        <prikaz> -> <jedenprikaz>
 * creates a val, var or while node and fills with data
 * @return created statement node
 */
ast_t *n_prikaz();

/**
 * @brief <telo/prikaz> -> <blok>
 *        <telo/prikaz> -> <jedenprikaz>
 * @return block or statement node
 */
ast_t *n_telo_prikaz();

/**
 * @brief <jedenprikaz> -> <ifprikaz>
 *        <jedenprikaz> -> <jednoduchy>
 * @return statement node
 */
ast_t *n_jedenprikaz();

/**
 * @brief <telo/then> -> <blok>
 *        <telo/then> -> <jedenprikazU>
 * @return block or statement node
 */
ast_t *n_telo_then();

/**
 * @brief <jedenprikazU> -> <ifuplny>
 *        <jedenprikazU> -> <jednoduchy>
 * @return statement node
 */
ast_t *n_jedenprikazu();

/**
 * @brief <jednoduchy> -> ID <poID>
 *        <jednoduchy> -> return <Rvyraz>
 *        <jednoduchy> -> <vyrazNeIDIf>
 * creates a return node and fills with returned value
 * @return statement or expression node
 */
ast_t *n_jednoduchy();

/**
 * @brief <poID> -> = <vyraz>
 *        <poID> -> <zvysok>
 * creates an assign node, or an ID node passed on as start of expression
 * @param id already consumed ID token
 * @return assign or expression node
 */
ast_t *n_poid(token_t id);

/**
 * @brief <Rvyraz> -> <vyraz>
 *        <Rvyraz> -> e
 * @return returned expression, NULL if return has no value
 */
ast_t *n_rvyraz();

// ------------------------------------------------------------------
// if
// ------------------------------------------------------------------

/**
 * @brief <ifprikaz> -> if <vyraz> then <telo/then> <else>
 * creates an if node with optional else branch
 * @return created if node
 */
ast_t *n_ifprikaz();

/**
 * @brief <else> -> else <telo/prikaz>
 *        <else> -> e
 * fills else branch of if node
 * @param ifn if node
 */
void n_else(ast_t *ifn);

/**
 * @brief <ifuplny> -> if <vyraz> then <telo/then> else <telo/then>
 * creates an if node with mandatory else branch
 * @return created if node
 */
ast_t *n_ifuplny();

/**
 * @brief <ifhodnota> -> if <vyraz> then <telo/vyraz> else <telo/vyraz>
 * creates an if node used as value (is_expr)
 * @return created if node
 */
ast_t *n_ifhodnota();

// ------------------------------------------------------------------
// for
// ------------------------------------------------------------------

/**
 * @brief <for> -> for <forheader> do <telo/prikaz>
 * creates a for node and fills with header and body
 * @return created for node
 */
ast_t *n_for();

/**
 * @brief <forheader> -> <generator> <guard>
 *        <forheader> -> INDENT <generator> <Mguard> DEDENT EOL
 * fills for node with generator and guards
 * @param loop for node
 */
void n_forheader(ast_t *loop);

/**
 * @brief <Mguard> -> EOL if <vyraz> <Mguard>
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

// ------------------------------------------------------------------
// match
// ------------------------------------------------------------------

/**
 * @brief <match> -> match INDENT <case> <Mcase> DEDENT
 *        <match> -> e
 * creates a match node and fills with matched value and cases
 * @param value already parsed expression before match
 * @return match node, or value when there is no match
 */
ast_t *n_match(ast_t *value);

/**
 * @brief <Mcase> -> EOL <case> <Mcase>
 *        <Mcase> -> e
 * appends case node to list of cases in match node
 * @param list head of cases list in match node
 */
void n_mcase(ast_t **list);

/**
 * @brief <case> -> case <vzor> <ifvyraz> => <vyraz>
 * creates a case node and fills with pattern, guard and body
 * @return created case node
 */
ast_t *n_case();

/**
 * @brief <ifvyraz> -> if <orvyraz>
 *        <ifvyraz> -> e
 * @return guard expression, NULL if case has no guard
 */
ast_t *n_ifvyraz();

/**
 * @brief <vzor> -> <literal>
 *        <vzor> -> _
 *        <vzor> -> ID <Nvzor>
 * creates a literal or wildcard pattern node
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

// ------------------------------------------------------------------
// expressions (precedence module)
// ------------------------------------------------------------------

/**
 * @brief <vyraz> -> <ifhodnota>
 *        <vyraz> -> ID <zvysok>
 *        <vyraz> -> <vyrazNeIDIf>
 * @return expression node
 */
ast_t *n_vyraz();

/**
 * @brief <vyrazNeIDIf> -> ( <zatvorka>
 *        <vyrazNeIDIf> -> <literal> <zvysok>
 *        <vyrazNeIDIf> -> <unar> <unarny> <Norvyraz> <match>
 * @return expression node
 */
ast_t *n_vyraz_ne_id_if();

/**
 * @brief <zatvorka> -> ) <zvysok>
 *        <zatvorka> -> <vyraz> ) <zvysok>
 * @return expression node
 */
ast_t *n_zatvorka();

/**
 * @brief <zvysok> -> <metoda> <Norvyraz> <match>
 * @param left already parsed start of expression
 * @return expression node
 */
ast_t *n_zvysok(ast_t *left);

/**
 * @brief <orvyraz> -> <unarny> <Norvyraz>
 * @return expression node
 */
ast_t *n_orvyraz();

/**
 * @brief <Norvyraz> -> <operator> <unarny> <Norvyraz>
 *        <Norvyraz> -> e
 * @param left already parsed left operand
 * @return expression node
 */
ast_t *n_norvyraz(ast_t *left);

/**
 * @brief <unarny> -> <unar> <unarny>
 *        <unarny> -> <operand>
 * @return expression node
 */
ast_t *n_unarny();

/**
 * @brief <unar> -> -
 *        <unar> -> !
 * @return unary operator token name
 */
tok_name_t n_unar();

/**
 * @brief <operator> -> *
 *        <operator> -> /
 *        <operator> -> +
 *        <operator> -> -
 *        <operator> -> <
 *        <operator> -> <=
 *        <operator> -> >
 *        <operator> -> >=
 *        <operator> -> ==
 *        <operator> -> !=
 *        <operator> -> &&
 *        <operator> -> ||
 * @return binary operator token name
 */
tok_name_t n_operator();

/**
 * @brief <operand> -> <term> <metoda>
 * @return expression node
 */
ast_t *n_operand();

/**
 * @brief <term> -> <literal>
 *        <term> -> ID
 *        <term> -> ( <Iterm> )
 * @return expression node
 */
ast_t *n_term();

/**
 * @brief <Iterm> -> <vyraz>
 *        <Iterm> -> e
 * @return expression node, NULL for ()
 */
ast_t *n_iterm();

/**
 * @brief <metoda> -> . ID <metoda>
 *        <metoda> -> ( <args> ) <metoda>
 *        <metoda> -> e
 * @param left already parsed object or function
 * @return member / call node, or left when there is no member or call
 */
ast_t *n_metoda(ast_t *left);

/**
 * @brief <args> -> <vyraz> <Narg>
 *        <args> -> e
 * @param list head of args list in call node
 */
void n_args(ast_t **list);

/**
 * @brief <Narg> -> , <args>
 *        <Narg> -> e
 * @param list head of args list in call node
 */
void n_narg(ast_t **list);

/**
 * @brief <literal> -> BOOL
 *        <literal> -> INT
 *        <literal> -> DOUBLE
 *        <literal> -> STRING
 * @return literal node
 */
ast_t *n_literal();

#endif
