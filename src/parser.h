/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#ifndef PARSER_H
#define PARSER_H

#include "list.h"
#include "lexer.h"
#include <stdio.h>
#include <stdbool.h>

// 1. <program> -> <prolog> <Mdef> EOF
/**
 * @brief 
 * 1. <program> -> <prolog> <Mdef> EOF
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_prog(dll_t *l);

/**
 * @brief 
 * 2. <prolog> -> import ID . * (ID == ifj26)
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_prolog(dll_t *l);

/**
 * @brief 
 * 3. <Mdef> -> EOL_SAME <def> <Mdef>
 * 4. <Mdef> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mdef(dll_t *l);

/**
 * @brief 
 * 5. <def> -> <main> <deffunkcie>
 * 6. <def> -> type ID = <union>
 * 7. <def> -> case class ID ( <params> )
 * 8. <def> -> extension ( <param> ) EOL_IN <deffunkcie> <Mdeffunkcie>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_def(dll_t *l);

/**
 * @brief 
 * 9. <main> -> @main <EOL>
 * 10. <main> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_main(dll_t *l);

/**
 * @brief 
 * 11. <EOL> -> EOL_SAME
 * 12. <EOL> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_eol(dll_t *l);

/**
 * @brief 
 * 13. <Mdeffunkcie> -> EOL_SAME <deffunkcie> <Mdeffunkcie>
 * 14. <Mdeffunkcie> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mdeffunkcie(dll_t *l);

/**
 * @brief 
 * 15. <deffunkcie> -> def ID <Mparams> <type> = <telo/vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_deffunkcie(dll_t *l);

/**
 * @brief 
 * 16. <Mparams> -> ( <params> ) <Mparams>
 * 17. <Mparams> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mparams(dll_t *l);

/**
 * @brief 
 * 18. <union> -> <datatypes> <Nunion>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_union(dll_t *l);

/**
 * @brief 
 * 19. <Nunion> -> | <datatypes> <Nunion>
 * 20. <Nunion> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nunion(dll_t *l);

/**
 * @brief 
 * 21. <datatypes> -> Int
 * 22. <datatypes> -> Double
 * 23. <datatypes> -> String
 * 24. <datatypes> -> Unit
 * 25. <datatypes> -> Boolean
 * 26. <datatypes> -> ID
 * 27. <datatypes> -> List [ <union> ]
 * 28. <datatypes> -> ( <list> ) => <datatypes>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_datatypes(dll_t *l);

/**
 * @brief 
 * 29. <list> -> <union> <Nlist>
 * 30. <list> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_list(dll_t *l);

/**
 * @brief 
 * 31. <Nlist> -> , <union> <Nlist>
 * 32. <Nlist> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nlist(dll_t *l);

/**
 * @brief 
 * 33. <type> -> : <union>
 * 34. <type> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_type(dll_t *l);

/**
 * @brief 
 * 35. <params> -> <param> <Nparam>
 * 36. <params> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_params(dll_t *l);

/**
 * @brief 
 * 37. <param> -> ID : <union>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_param(dll_t *l);

/**
 * @brief 
 * 38. <Nparam> -> , <params>
 * 39. <Nparam> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nparam(dll_t *l);

/**
 * @brief 
 * 40. <telo/vyraz> -> <blok>
 * 41. <telo/vyraz> -> <vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_telo_vyraz(dll_t *l);

/**
 * @brief 
 * 42. <blok> -> EOL_IN <riadok> <Mriadok>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_blok(dll_t *l);

/**
 * @brief 
 * 43. <Mriadok> -> EOL_SAME <riadok> <Mriadok>
 * 44. <Mriadok> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mriadok(dll_t *l);

/**
 * @brief 
 * 45. <riadok> -> <prikaz> <Mprikaz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_riadok(dll_t *l);

/**
 * @brief 
 * 46. <Mprikaz> -> ; <prikaz> <Mprikaz>
 * 47. <Mprikaz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mprikaz(dll_t *l);

/**
 * @brief 
 * 48. <prikaz> -> val ID <type> = <telo/vyraz>
 * 49. <prikaz> -> var ID <type> = <telo/vyraz>
 * 50. <prikaz> -> while <vyraz> do <blok>
 * 51. <prikaz> -> <for>
 * 52. <prikaz> -> <jedenprikaz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_prikaz(dll_t *l);

/**
 * @brief 
 * 53. <telo/prikaz> -> <blok>
 * 54. <telo/prikaz> -> <jedenprikaz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_telo_prikaz(dll_t *l);

/**
 * @brief 
 * 55. <jedenprikaz> -> ID = <vyraz>
 * 56. <jedenprikaz> -> return <Rvyraz>
 * 57. <jedenprikaz> -> <vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_jedenprikaz(dll_t *l);

/**
 * @brief 
 * 58. <Rvyraz> -> <vyraz>
 * 59. <Rvyraz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_rvyraz(dll_t *l);

/**
 * @brief 
 * 60. <if> -> if <vyraz> then <telo/prikaz> <else>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_if(dll_t *l);

/**
 * @brief 
 * 61. <else> -> <EOL> else <telo/prikaz>
 * 62. <else> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_else(dll_t *l);

/**
 * @brief 
 * 63. <for> -> for <forheader> do <telo/prikaz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_for(dll_t *l);

/**
 * @brief 
 * 64. <forheader> -> <generator> <guard>
 * 65. <forheader> -> <forsekcia> EOL_SAME
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_forheader(dll_t *l);

/**
 * @brief 
 * 66. <forsekcia> -> EOL_IN <generator> <Mguard>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_forsekcia(dll_t *l);

/**
 * @brief 
 * 67. <Mguard> -> EOL_SAME if <vyraz> <Mguard>
 * 68. <Mguard> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mguard(dll_t *l);

/**
 * @brief 
 * 69. <guard> -> if <vyraz> <guard>
 * 70. <guard> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_guard(dll_t *l);

/**
 * @brief 
 * 71. <generator> -> ID <- <vyraz> <range>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_generator(dll_t *l);

/**
 * @brief 
 * 72. <range> -> to <vyraz> <by>
 * 73. <range> -> until <vyraz> <by>
 * 74. <range> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_range(dll_t *l);

/**
 * @brief 
 * 75. <by> -> by <vyraz>
 * 76. <by> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_by(dll_t *l);

/**
 * @brief 
 * 77. <vyraz> -> ( <params> ) => <telo/vyraz>
 * 78. <vyraz> -> <if>
 * 79. <vyraz> -> <orvyraz> <match>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vyraz(dll_t *l);

/**
 * @brief 
 * 80. <match> -> match EOL_IN <case> <Mcase>
 * 81. <match> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_match(dll_t *l);

/**
 * @brief 
 * 82. <Mcase> -> EOL_SAME <case> <Mcase>
 * 83. <Mcase> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mcase(dll_t *l);

/**
 * @brief 
 * 84. <case> -> case <vzor> <ifvyraz> => <vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_case(dll_t *l);

/**
 * @brief 
 * 85. <ifvyraz> -> if <vyraz>
 * 86. <ifvyraz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_ifvyraz(dll_t *l);

/**
 * @brief 
 * 87. <vzor> -> <literal>
 * 88. <vzor> -> _
 * 89. <vzor> -> ID <Nvzor>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vzor(dll_t *l);

/**
 * @brief 
 * 90. <Nvzor> -> : <datatypes>
 * 91. <Nvzor> -> ( <Vargs> )
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nvzor(dll_t *l);

/**
 * @brief 
 * 92. <Vargs> -> ID <NVargs>
 * 93. <Vargs> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vargs(dll_t *l);

/**
 * @brief 
 * 94. <NVargs> -> , ID <NVargs>
 * 95. <NVargs> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nvargs(dll_t *l);

/**
 * @brief 
 * 96. <orvyraz> -> <orvyraz> <operator> <orvyraz>
 * 97. <orvyraz> -> <unar> <orvyraz>
 * 98. <orvyraz> -> <operand>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_orvyraz(dll_t *l);

/**
 * @brief 
 * 99. <unar> -> -
 * 100. <unar> -> !
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_unar(dll_t *l);

/**
 * @brief 
 * 101. <operator> -> *
 * 102. <operator> -> /
 * 103. <operator> -> +
 * 104. <operator> -> -
 * 105. <operator> -> <
 * 106. <operator> -> <=
 * 107. <operator> -> >
 * 108. <operator> -> >=
 * 109. <operator> -> ==
 * 110. <operator> -> !=
 * 111. <operator> -> ++
 * 112. <operator> -> &&
 * 113. <operator> -> ||
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_operator(dll_t *l);

/**
 * @brief 
 * 114. <operand> -> <term> <metoda>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_operand(dll_t *l);

/**
 * @brief 
 * 115. <term> -> <literal>
 * 116. <term> -> ID
 * 117. <term> -> ( <Iterm> )
 * 118. <term> -> List
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_term(dll_t *l);

/**
 * @brief 
 * 119. <Iterm> -> <vyraz> <range>
 * 120. <Iterm> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_iterm(dll_t *l);

/**
 * @brief 
 * 121. <metoda> -> . ID <metoda>
 * 122. <metoda> -> ( <args> ) <metoda>
 * 123. <metoda> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_metoda(dll_t *l);

/**
 * @brief 
 * 124. <args> -> <vyraz> <Narg>
 * 125. <args> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_args(dll_t *l);

/**
 * @brief 
 * 126. <Narg> -> , <args>
 * 127. <Narg> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_narg(dll_t *l);

/**
 * @brief 
 * 128. <literal> -> true
 * 129. <literal> -> false
 * 130. <literal> -> INT
 * 131. <literal> -> DOUBLE
 * 132. <literal> -> STRING
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_literal(dll_t *l);

/**
 * @brief used for terminal EOL and block
 * @param l list of tokens 
 * @param type type of EOL indicating blok
 * @return returns true if first token in list is EOL and has correct block property
 */
bool t_eol(dll_t *l, int type);

/**
 * @brief used for terminal keyword
 * @param l list of tokens 
 * @param k type of keyword
 * @return returns true if first token in list is KEYWORD and is the correct type
 */
bool t_keyword(dll_t *l, keyword_t k);

/**
 * @brief used for terminal id
 * @param l list of tokens 
 * @param id used for specifying the id (NULL if not needed)
 * @return returns true if first token in list is ID and is the specific string
 */
bool t_id(dll_t *l, char *id);

/**
 * @brief used for terminal
 * @param l list of tokens 
 * @param t name of token
 * @return returns true if first token in list is correct type
 */
bool t_symbol(dll_t *l, tok_name_t t);

#endif