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

/**
 * @brief categorizes EOL token to SAME, IN, OUT for block indent dedent logic 
 * @param t EOL token to be categorized based on value.i 
 * @return returns token/s based on value.i
 */
token_t eol_type(token_t *t);

/**
 * @brief provides next token to parser
 * @return returns next token from lexer
 */
token_t next_token();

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
 * 8. <def> -> extension ( <param> ) EOL_IN <deffunkcie> <Mdeffunkcie> EOL_OUT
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
 * 42. <blok> -> EOL_IN <riadok> <Mriadok> EOL_OUT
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
 * 55. <jedenprikaz> -> <ifprikaz>
 * 56. <jedenprikaz> -> <jednoduchy>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_jedenprikaz(dll_t *l);

/**
 * @brief 
 * 57. <telo/then> -> <blok>
 * 58. <telo/then> -> <jedenprikazU>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_telo_then(dll_t *l);

/**
 * @brief 
 * 59. <jedenprikazU> -> <ifuplny>
 * 60. <jedenprikazU> -> <jednoduchy>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_jedenprikazu(dll_t *l);

/**
 * @brief 
 * 61. <jednoduchy> -> ID <poID>
 * 62. <jednoduchy> -> return <Rvyraz>
 * 63. <jednoduchy> -> <vyrazNeIDIf>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_jednoduchy(dll_t *l);

/**
 * @brief 
 * 64. <poID> -> = <vyraz>
 * 65. <poID> -> <zvysok>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_poid(dll_t *l);

/**
 * @brief 
 * 66. <Rvyraz> -> <vyraz>
 * 67. <Rvyraz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_rvyraz(dll_t *l);

/**
 * @brief 
 * 68. <ifprikaz> -> if <vyraz> then <telo/then> <else>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_ifprikaz(dll_t *l);

/**
 * @brief 
 * 69. <else> -> else <telo/prikaz>
 * 70. <else> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_else(dll_t *l);

/**
 * @brief 
 * 71. <ifuplny> -> if <vyraz> then <telo/then> else <telo/then>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_ifuplny(dll_t *l);

/**
 * @brief 
 * 72. <ifhodnota> -> if <vyraz> then <telo/vyraz> else <telo/vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_ifhodnota(dll_t *l);

/**
 * @brief 
 * 73. <for> -> for <forheader> do <telo/prikaz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_for(dll_t *l);

/**
 * @brief 
 * 74. <forheader> -> <generator> <guard>
 * 75. <forheader> -> EOL_IN <generator> <Mguard> EOL_OUT EOL_SAME
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_forheader(dll_t *l);

/**
 * @brief 
 * 76. <Mguard> -> EOL_SAME if <vyraz> <Mguard>
 * 77. <Mguard> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mguard(dll_t *l);

/**
 * @brief 
 * 78. <guard> -> if <vyraz> <guard>
 * 79. <guard> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_guard(dll_t *l);

/**
 * @brief 
 * 80. <generator> -> ID <- <vyraz> <range>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_generator(dll_t *l);

/**
 * @brief 
 * 81. <range> -> to <vyraz> <by>
 * 82. <range> -> until <vyraz> <by>
 * 83. <range> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_range(dll_t *l);

/**
 * @brief 
 * 84. <by> -> by <vyraz>
 * 85. <by> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_by(dll_t *l);

/**
 * @brief 
 * 86. <vyraz> -> <ifhodnota>
 * 87. <vyraz> -> ID <zvysok>
 * 88. <vyraz> -> <vyrazNeIDIf>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vyraz(dll_t *l);

/**
 * @brief 
 * 89. <vyrazNeIDIf> -> ( <zatvorka>
 * 90. <vyrazNeIDIf> -> <literal> <zvysok>
 * 91. <vyrazNeIDIf> -> List <zvysok>
 * 92. <vyrazNeIDIf> -> <unar> <unarny> <Norvyraz> <match>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vyrazneidif(dll_t *l);

/**
 * @brief 
 * 93. <zatvorka> -> ) <poprazdnej>
 * 94. <zatvorka> -> ID <zatvorkaID>
 * 95. <zatvorka> -> <ifhodnota> <range> ) <zvysok>
 * 96. <zatvorka> -> <vyrazNeIDIf> <range> ) <zvysok>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_zatvorka(dll_t *l);

/**
 * @brief 
 * 97. <poprazdnej> -> => <telo/vyraz>
 * 98. <poprazdnej> -> <zvysok>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_poprazdnej(dll_t *l);

/**
 * @brief 
 * 99. <zatvorkaID> -> : <union> <Nparam> ) => <telo/vyraz>
 * 100. <zatvorkaID> -> <zvysok> <range> ) <zvysok>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_zatvorkaid(dll_t *l);

/**
 * @brief 
 * 101. <zvysok> -> <metoda> <Norvyraz> <match>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_zvysok(dll_t *l);

/**
 * @brief 
 * 102. <match> -> match EOL_IN <case> <Mcase> EOL_OUT
 * 103. <match> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_match(dll_t *l);

/**
 * @brief 
 * 104. <Mcase> -> EOL_SAME <case> <Mcase>
 * 105. <Mcase> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_mcase(dll_t *l);

/**
 * @brief 
 * 106. <case> -> case <vzor> <ifvyraz> => <vyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_case(dll_t *l);

/**
 * @brief 
 * 107. <ifvyraz> -> if <orvyraz>
 * 108. <ifvyraz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_ifvyraz(dll_t *l);

/**
 * @brief 
 * 109. <vzor> -> <literal>
 * 110. <vzor> -> _
 * 111. <vzor> -> ID <Nvzor>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vzor(dll_t *l);

/**
 * @brief 
 * 112. <Nvzor> -> : <datatypes>
 * 113. <Nvzor> -> ( <Vargs> )
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nvzor(dll_t *l);

/**
 * @brief 
 * 114. <Vargs> -> ID <NVargs>
 * 115. <Vargs> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_vargs(dll_t *l);

/**
 * @brief 
 * 116. <NVargs> -> , ID <NVargs>
 * 117. <NVargs> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_nvargs(dll_t *l);

/**
 * @brief 
 * 118. <orvyraz> -> <unarny> <Norvyraz>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_orvyraz(dll_t *l);

/**
 * @brief 
 * 119. <Norvyraz> -> <operator> <unarny> <Norvyraz>
 * 120. <Norvyraz> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_norvyraz(dll_t *l);

/**
 * @brief 
 * 121. <unarny> -> <unar> <unarny>
 * 122. <unarny> -> <operand>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_unarny(dll_t *l);

/**
 * @brief 
 * 123. <unar> -> -
 * 124. <unar> -> !
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_unar(dll_t *l);

/**
 * @brief 
 * 125. <operator> -> *
 * 126. <operator> -> /
 * 127. <operator> -> +
 * 128. <operator> -> -
 * 129. <operator> -> <
 * 130. <operator> -> <=
 * 131. <operator> -> >
 * 132. <operator> -> >=
 * 133. <operator> -> ==
 * 134. <operator> -> !=
 * 135. <operator> -> ++
 * 136. <operator> -> &&
 * 137. <operator> -> ||
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_operator(dll_t *l);

/**
 * @brief 
 * 138. <operand> -> <term> <metoda>
 * 
 * @param l list of tokens
 * @return returns true if tokens follow procedure defined above
 */
bool n_operand(dll_t *l);

/**
 * @brief 
 * 139. <term> -> <literal>
 * 140. <term> -> ID
 * 141. <term> -> ( <Iterm> )
 * 142. <term> -> List
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_term(dll_t *l);

/**
 * @brief 
 * 143. <Iterm> -> <vyraz> <range>
 * 144. <Iterm> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_iterm(dll_t *l);

/**
 * @brief 
 * 145. <metoda> -> . ID <metoda>
 * 146. <metoda> -> ( <args> ) <metoda>
 * 147. <metoda> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_metoda(dll_t *l);

/**
 * @brief 
 * 148. <args> -> <vyraz> <Narg>
 * 149. <args> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_args(dll_t *l);

/**
 * @brief 
 * 150. <Narg> -> , <args>
 * 151. <Narg> -> e
 * 
 * @param l list of tokens
 * @return returns true if tokens follow one of the procedures defined above
 */
bool n_narg(dll_t *l);

/**
 * @brief 
 * 152. <literal> -> true
 * 153. <literal> -> false
 * 154. <literal> -> INT
 * 155. <literal> -> DOUBLE
 * 156. <literal> -> STRING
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