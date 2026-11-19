/*
 * Testy precedencnej analyzy (precedence_table.c) - verzia s '.', &&, ||, unit,
 * volaniami funkcii, metodami a if vyrazom.
 *
 * Preklad:
 *   gcc -std=c11 -Wall -Wextra -g precedence_tests.c precedence_table.c stack_precedence.c ast_stub.c -o tests
 *   ./tests
 *
 * CAST 1 - s_postfix po kazdom tokene:
 *   tokeny sa posielaju cez precedence_push, posledny krok je TOK_EOL (to iste robi end_of_exp).
 *   Kazdy operand sa vypise ako "i", unarne minus ako "-u", negacia "!", clen ".".
 *   Volanie f(...): argumenty sa na s_postfix najprv objavia ako bezne vyrazy; ked sa volanie
 *   zredukuje (az pri tokene ZA jeho ')'), argumenty zmiznu a namiesto nich je jeden operand "i"
 *   (hotovy uzol AST_CALL). Napr. f(i, i)*i: po ')' je "i i", po '*' uz len "i".
 *
 * CAST 2 - strom z end_of_exp:
 *   Test obsahuje maly parser (rovnaky postup ako ma mat vas parser):
 *     - tokeny posiela cez precedence_push,
 *     - volania funkcii a metod spracuje precedencna analyza sama (i( -> FOO),
 *     - if ... then ... else ... na mieste operandu spracuje parser (vlastnymi zasobnikmi)
 *       a vlozi ho cez precedence_push_node,
 *     - vyraz ukonci na EOF, 'then', 'else' a na ',' alebo ')', ktore nepatria do zatvorky
 *       ani volania v tomto vyraze, a zavola end_of_exp.
 *   Strom sa vypise takto:
 *     (a + b)      binarny operator          (-a)  (!a)   unarny operator
 *     x.length     AST_MEMBER                f(a, b)      AST_CALL
 *     x.plus(12)   volanie metody = AST_CALL, ktoreho prvy argument je AST_MEMBER s name == NULL
 *     ()           unit                      (if c then a else b)   AST_IF
 *   Pri chybnom vyraze ma end_of_exp vratit NULL.
 *
 * CAST 3 - priority podla specifikacie IFJ26 (==/!= nizsie ako <, && vyssie ako ||, ...).
 *   Ak zlyhaju, chyba je v prec_table, nie vo zvysku kodu.
 *
 * Ocakavane vysledky su vygenerovane nezavislou referenciou podla specifikacie, nie z precedence_table.c.
 * Kazdy test bezi v samostatnom procese (fork), pad alebo nekonecny cyklus nezastavi ostatne.
 * V testoch sa nepouziva literal 0 (unit sa pri vypise rozpoznava podla nuloveho obsahu literalu).
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "precedence_table.h"

#define TIMEOUT_SEC 2
#define MAX_TOKENS  128
#define MAX_STEPS   64
#define BUF         2048

/* ------------------------------------------------------------------ */
/* Vypis symbolov, tokenov a operatorov                                */
/* ------------------------------------------------------------------ */

static const char *sym_name(Symbols s)
{
    switch (s) {
    case id_not:            return "!";
    case id_negative:       return "-u";
    case id_multipy:        return "*";
    case id_divide:         return "/";
    case id_plus:           return "+";
    case id_minus:          return "-";
    case id_less_than:      return "<";
    case id_less_equal:     return "<=";
    case id_greater_than:   return ">";
    case id_greater_equal:  return ">=";
    case id_equal:          return "==";
    case id_not_equal:      return "!=";
    case id_or:             return "||";
    case id_and:            return "&&";
    case id_dot:            return ".";
    case id_foo:            return "FOO";
    case id_comma:          return ",";
    case id_left_bracket:   return "(";
    case id_right_bracket:  return ")";
    case id_identifier:     return "i";
    case id_dollar:         return "$";
    case yields_precednece: return "[yields_precednece]";
    case takes_precednece:  return "[takes_precednece]";
    case equal_precedence:  return "[equal_precedence]";
    case non_term:          return "E";
    case id_error:          return "ERR";
    default:                return "?";
    }
}

static const char *op_str(tok_name_t t)
{
    switch (t) {
    case TOK_PLUS:       return "+";
    case TOK_MINUS:      return "-";
    case TOK_STAR:       return "*";
    case TOK_DIV:        return "/";
    case TOK_NOT:        return "!";
    case TOK_LESS:       return "<";
    case TOK_GREATER:    return ">";
    case TOK_LESS_EQ:    return "<=";
    case TOK_GREATER_EQ: return ">=";
    case TOK_EQUALS:     return "==";
    case TOK_NOT_EQ:     return "!=";
    case TOK_AND:        return "&&";
    case TOK_OR_2:       return "||";
    case TOK_DOT:        return ".";
    case TOK_L_PARENTH:  return "(";
    case TOK_R_PARENTH:  return ")";
    case TOK_COMMA:      return ",";
    case TOK_EOL:        return "EOL";
    case TOK_EOF:        return "EOF";
    default:             return "?";
    }
}

/* ------------------------------------------------------------------ */
/* Tokeny z textu                                                      */
/* ------------------------------------------------------------------ */

static token_t toks[MAX_TOKENS + 2];
static int ntok, pos;

static token_t make_token(tok_name_t name)
{
    token_t t;
    memset(&t, 0, sizeof t);
    t.name = name;
    return t;
}

static char *copy_str(const char *s, size_t len)
{
    char *d = malloc(len + 1);
    if (d == NULL) { perror("malloc"); exit(3); }
    memcpy(d, s, len);
    d[len] = '\0';
    return d;
}

static void tokenize(const char *expr)
{
    ntok = 0;
    pos = 0;
    const char *p = expr;
    while (*p && ntok < MAX_TOKENS) {
        if (*p == ' ') { p++; continue; }
        if (isalpha((unsigned char)*p) || *p == '_') {
            const char *st = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            size_t len = (size_t)(p - st);
            token_t t;
            if (len == 2 && !strncmp(st, "if", 2))        { t = make_token(TOK_KEYWORD); t.value.k = IF; }
            else if (len == 4 && !strncmp(st, "then", 4)) { t = make_token(TOK_KEYWORD); t.value.k = THEN; }
            else if (len == 4 && !strncmp(st, "else", 4)) { t = make_token(TOK_KEYWORD); t.value.k = ELSE; }
            else {
                t = make_token(TOK_ID);
                t.value.s.data = copy_str(st, len);
                t.value.s.length = len;
                t.value.s.allocated = len + 1;
            }
            toks[ntok++] = t;
            continue;
        }
        if (isdigit((unsigned char)*p)) {
            int v = 0;
            while (isdigit((unsigned char)*p)) v = v * 10 + (*p++ - '0');
            toks[ntok] = make_token(TOK_INT_LIT);
            toks[ntok++].value.i = v;
            continue;
        }
        tok_name_t t;
        if      (p[0] == '<' && p[1] == '=') { t = TOK_LESS_EQ;    p += 2; }
        else if (p[0] == '>' && p[1] == '=') { t = TOK_GREATER_EQ; p += 2; }
        else if (p[0] == '=' && p[1] == '=') { t = TOK_EQUALS;     p += 2; }
        else if (p[0] == '!' && p[1] == '=') { t = TOK_NOT_EQ;     p += 2; }
        else if (p[0] == '&' && p[1] == '&') { t = TOK_AND;        p += 2; }
        else if (p[0] == '|' && p[1] == '|') { t = TOK_OR_2;       p += 2; }
        else {
            switch (*p) {
            case '+': t = TOK_PLUS; break;
            case '-': t = TOK_MINUS; break;
            case '*': t = TOK_STAR; break;
            case '/': t = TOK_DIV; break;
            case '!': t = TOK_NOT; break;
            case '(': t = TOK_L_PARENTH; break;
            case ')': t = TOK_R_PARENTH; break;
            case '<': t = TOK_LESS; break;
            case '>': t = TOK_GREATER; break;
            case '.': t = TOK_DOT; break;
            case ',': t = TOK_COMMA; break;
            default:
                fprintf(stderr, "tokenize: neznamy znak '%c' v \"%s\"\n", *p, expr);
                exit(2);
            }
            p++;
        }
        toks[ntok++] = make_token(t);
    }
    toks[ntok] = make_token(TOK_EOF);
    toks[ntok + 1] = make_token(TOK_EOF);
}

static void token_to_text(token_t t, char *out, size_t size)
{
    if (t.name == TOK_ID)           snprintf(out, size, "%s", t.value.s.data);
    else if (t.name == TOK_INT_LIT) snprintf(out, size, "%d", t.value.i);
    else if (t.name == TOK_KEYWORD) snprintf(out, size, "%s", t.value.k == IF ? "if" : t.value.k == THEN ? "then" : "else");
    else                            snprintf(out, size, "%s", op_str(t.name));
}

/* ------------------------------------------------------------------ */
/* Vypis zasobnika a stromu                                            */
/* ------------------------------------------------------------------ */

static void append(char *out, size_t size, const char *s)
{
    strncat(out, s, size - strlen(out) - 1);
}

/* zasobnik od dna po vrchol, napr. "i i +" alebo "(prazdny)" */
static void stack_to_str(stack *st, char *out, size_t size)
{
    Symbols tmp[512];
    int n = 0;
    for (stack_el *e = st->top; e != NULL && n < 512; e = e->next)
        tmp[n++] = e->symbol;
    out[0] = '\0';
    if (n == 0) { append(out, size, "(prazdny)"); return; }
    for (int k = n - 1; k >= 0; k--) {
        append(out, size, sym_name(tmp[k]));
        if (k > 0) append(out, size, " ");
    }
}

static void tree_to_str(const ast_t *n, char *out, size_t size, int depth);

static void args_to_str(const ast_t *a, char *out, size_t size, int depth)
{
    bool first = true;
    for (; a != NULL; a = a->next) {
        if (!first) append(out, size, ", ");
        tree_to_str(a, out, size, depth + 1);
        first = false;
    }
}

static void tree_to_str(const ast_t *n, char *out, size_t size, int depth)
{
    char num[32];
    if (depth > 200) { append(out, size, "<PRILIS HLBOKY STROM>"); return; }
    if (n == NULL)   { append(out, size, "NULL"); return; }

    switch (n->kind) {
    case AST_ID:
        append(out, size, n->name ? n->name : "<ID bez mena>");
        break;
    case AST_LITERAL:
        if (n->as.literal.value.s.data == NULL) {
            append(out, size, "()");                       /* unit */
        } else {
            snprintf(num, sizeof num, "%d", n->as.literal.value.i);
            append(out, size, num);
        }
        break;
    case AST_UNOP:
        append(out, size, "(");
        append(out, size, op_str(n->as.unop.op));
        tree_to_str(n->as.unop.operand, out, size, depth + 1);
        append(out, size, ")");
        break;
    case AST_BINOP:
        append(out, size, "(");
        tree_to_str(n->as.binop.left, out, size, depth + 1);
        append(out, size, " ");
        append(out, size, op_str(n->as.binop.op));
        append(out, size, " ");
        tree_to_str(n->as.binop.right, out, size, depth + 1);
        append(out, size, ")");
        break;
    case AST_MEMBER:
        if (n->name == NULL) {
            append(out, size, "<PRIJEMCA MIMO VOLANIA>");
            break;
        }
        tree_to_str(n->as.member.object, out, size, depth + 1);
        append(out, size, ".");
        append(out, size, n->name);
        break;
    case AST_CALL: {
        const ast_t *args = n->as.call.args;
        if (args != NULL && args->kind == AST_MEMBER && args->name == NULL) {
            /* volanie metody: prvy argument je prijemca */
            tree_to_str(args->as.member.object, out, size, depth + 1);
            append(out, size, ".");
            args = args->next;
        }
        append(out, size, n->name ? n->name : "<CALL bez mena>");
        append(out, size, "(");
        args_to_str(args, out, size, depth);
        append(out, size, ")");
        break;
    }
    case AST_IF:
        append(out, size, "(if ");
        tree_to_str(n->as.if_node.cond, out, size, depth + 1);
        append(out, size, " then ");
        tree_to_str(n->as.if_node.then_node, out, size, depth + 1);
        append(out, size, " else ");
        tree_to_str(n->as.if_node.else_node, out, size, depth + 1);
        append(out, size, ")");
        break;
    default:
        snprintf(num, sizeof num, "<kind %d>", (int)n->kind);
        append(out, size, num);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Maly parser vyrazov (rovnaky postup, aky ma mat vas parser)        */
/* ------------------------------------------------------------------ */

static token_t cur(void)  { return toks[pos]; }
static void next(void)    { if (toks[pos].name != TOK_EOF) pos++; }
static bool is_kw(token_t t, keyword_t k) { return t.name == TOK_KEYWORD && t.value.k == k; }
static bool is_operand_token(token_t t)
{
    return t.name == TOK_ID || t.name == TOK_INT_LIT || t.name == TOK_DOUBLE_LIT ||
           t.name == TOK_STRING_LIT || t.name == TOK_BOOL;
}

static ast_t *parse_expression(void);

/* if podmienka then vyraz else vyraz */
static ast_t *parse_if_expression(void)
{
    next();                                   /* if */
    ast_t *cond = parse_expression();
    if (cond == NULL || !is_kw(cur(), THEN)) return NULL;
    next();
    ast_t *then_b = parse_expression();
    if (then_b == NULL || !is_kw(cur(), ELSE)) return NULL;
    next();
    ast_t *else_b = parse_expression();
    if (else_b == NULL) return NULL;

    ast_t *node = ast_new(AST_IF);
    node->as.if_node.cond = cond;
    node->as.if_node.then_node = then_b;
    node->as.if_node.else_node = else_b;
    node->as.if_node.is_expr = true;
    return node;
}

/* Posiela tokeny do precedencnej analyzy, kym nepride koniec vyrazu, potom zavola end_of_exp. */
static ast_t *parse_expression(void)
{
    stack s, s_postfix;
    precedence_init(&s);
    s_postfix_init(&s_postfix);

    int depth = 0;                 /* pocet otvorenych '(' v tomto vyraze */
    bool expect_operand = true;

    for (;;) {
        token_t t = cur();

        /* koniec vyrazu urcuje parser: ',' a ')' iba ak nepatria do zatvorky/volania tohto vyrazu */
        if (t.name == TOK_EOF || (t.name == TOK_COMMA && depth == 0) || (t.name == TOK_R_PARENTH && depth == 0) ||
            is_kw(t, THEN) || is_kw(t, ELSE))
            break;

        if (expect_operand && is_kw(t, IF)) {
            precedence_push_node(&s, &s_postfix, parse_if_expression());
            expect_operand = false;
            continue;
        }
        if (t.name == TOK_L_PARENTH) depth++;
        if (t.name == TOK_R_PARENTH) depth--;
        precedence_push(&s, &s_postfix, t);
        expect_operand = !(is_operand_token(t) || t.name == TOK_R_PARENTH);
        next();
    }

    ast_t *tree = end_of_exp(&s, &s_postfix);
    prec_stack_dispose(&s);
    prec_stack_dispose(&s_postfix);
    return tree;
}

/* ------------------------------------------------------------------ */
/* Testovacie pripady                                                  */
/* ------------------------------------------------------------------ */

typedef struct {
    const char *text;
    const char *after[MAX_STEPS + 1];   /* s_postfix po kazdom tokene, posledny = po TOK_EOL */
} step_case_t;

typedef struct {
    const char *text;
    const char *expected;               /* NULL = end_of_exp ma vratit NULL */
    const char *comment;
} ast_case_t;

static const step_case_t step_tests[] = {
    /* ================= zakladne ================= */
    /* 1. jeden operand */
    { "i", { "(prazdny)", "i" } },
    /* 2. jedna operacia */
    { "i+i", { "(prazdny)", "i", "i", "i i +" } },
    /* 3. ina operacia */
    { "i*i", { "(prazdny)", "i", "i", "i i *" } },
    /* 4. * ma prednost pred + */
    { "i+i*i", { "(prazdny)", "i", "i", "i i", "i i", "i i i * +" } },
    /* 5. * sa zredukuje pri prichode + */
    { "i*i+i", { "(prazdny)", "i", "i", "i i *", "i i *", "i i * i +" } },
    /* 6. lava asociativita */
    { "i-i-i", { "(prazdny)", "i", "i", "i i -", "i i -", "i i - i -" } },
    /* 7. zatvorky okolo operandu */
    { "(i)", { "(prazdny)", "(prazdny)", "i", "i" } },
    /* 8. zatvorky menia prioritu */
    { "(i+i)*i", { "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i + i *" } },
    /* 9. relacny operator */
    { "i<i", { "(prazdny)", "i", "i", "i i <" } },
    /* 10. == ma nizsiu prioritu ako + */
    { "i+i==i", { "(prazdny)", "i", "i", "i i +", "i i +", "i i + i ==" } },
    /* ================= zlozitejsie ================= */
    /* 11. * a / zlava */
    { "i*i/i", { "(prazdny)", "i", "i", "i i *", "i i *", "i i * i /" } },
    /* 12. - a + zlava */
    { "i-i+i", { "(prazdny)", "i", "i", "i i -", "i i -", "i i - i +" } },
    /* 13. * v strede */
    { "i+i*i-i", { "(prazdny)", "i", "i", "i i", "i i", "i i i * +", "i i i * +", "i i i * + i -" } },
    /* 14. dva sucinny */
    { "i*i+i*i", { "(prazdny)", "i", "i", "i i *", "i i *", "i i * i", "i i * i", "i i * i i * +" } },
    /* 15. vsetky styri operatory */
    { "i/i-i*i/i", { "(prazdny)", "i", "i", "i i /", "i i /", "i i / i", "i i / i", "i i / i i *", "i i / i i *", "i i / i i * i / -" } },
    /* 16. sucin a podiel v strede */
    { "i-i*i/i+i", { "(prazdny)", "i", "i", "i i", "i i", "i i i *", "i i i *", "i i i * i / -", "i i i * i / -", "i i i * i / - i +" } },
    /* 17. dvojite zatvorky */
    { "((i))", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i" } },
    /* 18. zatvorka vpravo */
    { "i*(i+i)", { "(prazdny)", "i", "i", "i", "i i", "i i", "i i i +", "i i i + *" } },
    /* 19. zatvorka meni asociativitu */
    { "i-(i-i)", { "(prazdny)", "i", "i", "i", "i i", "i i", "i i i -", "i i i - -" } },
    /* 20. dve zatvorky */
    { "(i+i)*(i-i)", { "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i +", "i i + i", "i i + i", "i i + i i -", "i i + i i - *" } },
    /* 21. vnorene zatvorky */
    { "((i+i)*i)/i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i + i *", "i i + i *", "i i + i *", "i i + i * i /" } },
    /* 22. hlboko vnorene */
    { "i*(i+(i-i))/i", { "(prazdny)", "i", "i", "i", "i i", "i i", "i i", "i i i", "i i i", "i i i i -", "i i i i - +", "i i i i - + *", "i i i i - + *", "i i i i - + * i /" } },
    /* 23. trojite zatvorky */
    { "(((i+i)))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i +" } },
    /* 24. relacny > */
    { "i>i", { "(prazdny)", "i", "i", "i i >" } },
    /* 25. relacny <= */
    { "i<=i", { "(prazdny)", "i", "i", "i i <=" } },
    /* 26. relacny >= */
    { "i>=i", { "(prazdny)", "i", "i", "i i >=" } },
    /* 27. relacny != */
    { "i!=i", { "(prazdny)", "i", "i", "i i !=" } },
    /* 28. aritmetika vpravo */
    { "i<=i+i", { "(prazdny)", "i", "i", "i i", "i i", "i i i + <=" } },
    /* 29. aritmetika na oboch stranach */
    { "i*i>i-i", { "(prazdny)", "i", "i", "i i *", "i i *", "i i * i", "i i * i", "i i * i i - >" } },
    /* 30. aritmetika okolo != */
    { "i-i!=i/i", { "(prazdny)", "i", "i", "i i -", "i i -", "i i - i", "i i - i", "i i - i i / !=" } },
    /* 31. relacny v zatvorke */
    { "(i<i)", { "(prazdny)", "(prazdny)", "i", "i", "i i <", "i i <" } },
    /* 32. zatvorky okolo == */
    { "(i+i)*i==i-(i/i)", { "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i + i *", "i i + i *", "i i + i * i", "i i + i * i", "i i + i * i", "i i + i * i i", "i i + i * i i", "i i + i * i i i /", "i i + i * i i i / - ==" } },
    /* 33. povodny zlozity vyraz */
    { "(i+i*i)-i/i >= i-i-i", { "(prazdny)", "(prazdny)", "i", "i", "i i", "i i", "i i i * +", "i i i * +", "i i i * +", "i i i * + i", "i i i * + i", "i i i * + i i / -", "i i i * + i i / -", "i i i * + i i / - i", "i i i * + i i / - i", "i i i * + i i / - i i -", "i i i * + i i / - i i -", "i i i * + i i / - i i - i - >=" } },
    /* 34. najzlozitejsi */
    { "((i-i)*(i+i)/i)<(i+i)*(i-i*i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i -", "i i -", "i i -", "i i -", "i i - i", "i i - i", "i i - i i +", "i i - i i + *", "i i - i i + *", "i i - i i + * i /", "i i - i i + * i /", "i i - i i + * i /", "i i - i i + * i /", "i i - i i + * i / i", "i i - i i + * i / i", "i i - i i + * i / i i +", "i i - i i + * i / i i +", "i i - i i + * i / i i +", "i i - i i + * i / i i +", "i i - i i + * i / i i + i", "i i - i i + * i / i i + i", "i i - i i + * i / i i + i i", "i i - i i + * i / i i + i i", "i i - i i + * i / i i + i i i * -", "i i - i i + * i / i i + i i i * - * <" } },
    /* ================= unarne ================= */
    /* 35. unarne minus */
    { "-i", { "(prazdny)", "(prazdny)", "i -u" } },
    /* 36. negacia */
    { "!i", { "(prazdny)", "(prazdny)", "i !" } },
    /* 37. unarne za operatorom */
    { "i*-i", { "(prazdny)", "i", "i", "i", "i i -u *" } },
    /* 38. unarne a binarne minus */
    { "-i-i", { "(prazdny)", "(prazdny)", "i -u", "i -u", "i -u i -" } },
    /* 39. binarne a hned unarne minus */
    { "i--i", { "(prazdny)", "i", "i", "i", "i i -u -" } },
    /* 40. unarne ma prednost pred * */
    { "-i*i", { "(prazdny)", "(prazdny)", "i -u", "i -u", "i -u i *" } },
    /* 41. unarne v strede */
    { "i+-i*i", { "(prazdny)", "i", "i", "i", "i i -u", "i i -u", "i i -u i * +" } },
    /* 42. unarne pred zatvorkou */
    { "-(i+i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i + -u" } },
    /* 43. unarne v zatvorke */
    { "(-i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i -u", "i -u" } },
    /* 44. negacia porovnania */
    { "!(i<i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i <", "i i < !" } },
    /* 45. negacia ma prednost pred == */
    { "!i==i", { "(prazdny)", "(prazdny)", "i !", "i !", "i ! i ==" } },
    /* 46. unarne a zatvorky */
    { "-i/(i-i)", { "(prazdny)", "(prazdny)", "i -u", "i -u", "i -u", "i -u i", "i -u i", "i -u i i -", "i -u i i - /" } },
    /* ================= logicke && || ================= */
    /* 47. a zaroven */
    { "i&&i", { "(prazdny)", "i", "i", "i i &&" } },
    /* 48. alebo */
    { "i||i", { "(prazdny)", "i", "i", "i i ||" } },
    /* 49. && potom || */
    { "i&&i||i", { "(prazdny)", "i", "i", "i i &&", "i i &&", "i i && i ||" } },
    /* 50. negacia pred && */
    { "!i&&i", { "(prazdny)", "(prazdny)", "i !", "i !", "i ! i &&" } },
    /* 51. porovnania spojene && */
    { "i<i&&i>i", { "(prazdny)", "i", "i", "i i <", "i i <", "i i < i", "i i < i", "i i < i i > &&" } },
    /* 52. == a != spojene || */
    { "i==i||i!=i", { "(prazdny)", "i", "i", "i i ==", "i i ==", "i i == i", "i i == i", "i i == i i != ||" } },
    /* 53. && zlava */
    { "i&&i&&i", { "(prazdny)", "i", "i", "i i &&", "i i &&", "i i && i &&" } },
    /* ================= clen . ================= */
    /* 54. clen */
    { "i.i", { "(prazdny)", "i", "i", "i i ." } },
    /* 55. retazenie clenov */
    { "i.i.i", { "(prazdny)", "i", "i", "i i .", "i i .", "i i . i ." } },
    /* 56. clen na zatvorke */
    { "(i+i).i", { "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i + i ." } },
    /* 57. clen ma prednost pred unarnym - */
    { "-i.i", { "(prazdny)", "(prazdny)", "i", "i", "i i . -u" } },
    /* 58. clen ma prednost pred ! */
    { "!i.i", { "(prazdny)", "(prazdny)", "i", "i", "i i . !" } },
    /* 59. clen v strede vyrazu */
    { "i+i.i*i", { "(prazdny)", "i", "i", "i i", "i i", "i i i .", "i i i .", "i i i . i * +" } },
    /* 60. clen na oboch stranach == */
    { "i.i==i.i", { "(prazdny)", "i", "i", "i i .", "i i .", "i i . i", "i i . i", "i i . i i . ==" } },
    /* ================= unit () ================= */
    /* 61. samotny unit */
    { "()", { "(prazdny)", "(prazdny)", "i" } },
    /* 62. porovnanie s unit */
    { "i==()", { "(prazdny)", "i", "i", "i", "i i ==" } },
    /* 63. unit v zatvorkach */
    { "(())", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i" } },
    /* ================= volania funkcii ================= */
    /* 64. bez argumentov */
    { "f()", { "(prazdny)", "(prazdny)", "(prazdny)", "i" } },
    /* 65. jeden argument */
    { "f(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i" } },
    /* 66. dva argumenty */
    { "f(i, i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i" } },
    /* 67. tri argumenty */
    { "f(i, i, i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i i", "i i i", "i" } },
    /* 68. styri argumenty */
    { "f(i, i, i, i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i i", "i i i", "i i i", "i i i i", "i" } },
    /* 69. argument je sucet */
    { "f(i+i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i" } },
    /* 70. argument je sucin */
    { "f(i*i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i *", "i" } },
    /* 71. priorita v argumente */
    { "f(i+i*i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i i", "i i i * +", "i" } },
    /* 72. priorita v argumente zlava */
    { "f(i*i+i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i *", "i i *", "i i * i +", "i" } },
    /* 73. lava asociativita v argumente */
    { "f(i-i-i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i -", "i i -", "i i - i -", "i" } },
    /* 74. zatvorka v argumente */
    { "f((i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i" } },
    /* 75. zatvorky menia prioritu v argumente */
    { "f((i+i)*i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i +", "i i + i *", "i" } },
    /* 76. dva vyrazy ako argumenty */
    { "f(i+i, i*i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i +", "i i +", "i i + i", "i i + i", "i i + i i *", "i" } },
    /* 77. zlozite vyrazy ako argumenty */
    { "f(i+i*i, i-i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i i", "i i i * +", "i i i * +", "i i i * + i", "i i i * + i", "i i i * + i i -", "i" } },
    /* 78. unarne minus v argumente */
    { "f(-i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i -u", "i" } },
    /* 79. negacia v argumente */
    { "f(!i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i !", "i" } },
    /* 80. unarne v dvoch argumentoch */
    { "f(-i, !i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i -u", "i -u", "i -u", "i -u i !", "i" } },
    /* 81. relacny argument */
    { "f(i<i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i <", "i" } },
    /* 82. == a != ako argumenty */
    { "f(i==i, i!=i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i ==", "i i ==", "i i == i", "i i == i", "i i == i i !=", "i" } },
    /* 83. logicky argument */
    { "f(i&&i||i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i &&", "i i &&", "i i && i ||", "i" } },
    /* 84. clen ako argument */
    { "f(i.i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i .", "i" } },
    /* 85. retazenie clenov v argumente */
    { "f(i.i.i, i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i .", "i i .", "i i . i .", "i i . i .", "i i . i . i", "i" } },
    /* 86. unit ako argument */
    { "f(())", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i" } },
    /* 87. unit a dalsi argument */
    { "f((), i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i" } },
    /* 88. volanie vpravo od + */
    { "i+f(i)", { "(prazdny)", "i", "i", "i", "i", "i i", "i i +" } },
    /* 89. volanie vlavo od + */
    { "f(i)+i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i +" } },
    /* 90. volanie ako operand * */
    { "i*f(i+i)", { "(prazdny)", "i", "i", "i", "i", "i i", "i i", "i i i +", "i i *" } },
    /* 91. dve volania vo vyraze */
    { "f(i)*g(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i *" } },
    /* 92. tri volania a priorita */
    { "f(i)+g(i)*h(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i", "i i", "i i", "i i", "i i i", "i i i * +" } },
    /* 93. po ')' sa argumenty zlozia az pri dalsom tokene */
    { "f(i, i)*i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i", "i", "i", "i i *" } },
    /* 94. unarne minus pred volanim */
    { "-f(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i -u" } },
    /* 95. negacia pred volanim */
    { "!f(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i !" } },
    /* 96. volanie v zatvorkach */
    { "(f(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i" } },
    /* 97. volanie v zatvorke a priorita */
    { "(f(i)+i)*i", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i +", "i i +", "i i +", "i i + i *" } },
    /* 98. clen na vysledku volania */
    { "f(i).i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i ." } },
    /* 99. retazenie clenov na vysledku */
    { "f(i).i.i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i .", "i i .", "i i . i ." } },
    /* 100. metoda s argumentom */
    { "i.f(i)", { "(prazdny)", "i", "i", "i", "i", "i i", "i i ." } },
    /* 101. metoda bez argumentov */
    { "i.f()", { "(prazdny)", "i", "i", "i", "i", "i i ." } },
    /* 102. metoda, vyraz v argumente a clen */
    { "i.f(i+i, i).i", { "(prazdny)", "i", "i", "i", "i", "i i", "i i", "i i i +", "i i i +", "i i i + i", "i i .", "i i .", "i i . i ." } },
    /* 103. vnorene volanie */
    { "f(g(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i" } },
    /* 104. trojite vnorenie */
    { "f(g(h(i)))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i" } },
    /* 105. vnorene volanie ako prvy argument */
    { "f(g(i), i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i", "i" } },
    /* 106. vnorene volanie ako posledny argument */
    { "f(i, g(i, i))", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i i", "i i", "i i i", "i i", "i" } },
    /* 107. sucet volani ako argument */
    { "f(g(i)+h(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i +", "i" } },
    /* 108. dve vnorene volania */
    { "f(g(i), h(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i", "i" } },
    /* 109. porovnanie dvoch volani */
    { "f(i)==g(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i ==" } },
    /* 110. volania v porovnani s aritmetikou */
    { "f(i)<g(i)+i", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i", "i i", "i i i + <" } },
    /* 111. relacny a logicky argument */
    { "f(i<i, i&&i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i i <", "i i <", "i i < i", "i i < i", "i i < i i &&", "i" } },
    /* 112. clen na vnorenom volani */
    { "f(g(i).i)", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i i .", "i" } },
    /* 113. metoda ako argument */
    { "f(i.g(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i i", "i i .", "i" } },
    /* 114. volanie ako argument metody */
    { "i.f(g(i))", { "(prazdny)", "i", "i", "i", "i", "i", "i", "i i", "i i", "i i ." } },
    /* 115. unarne pred vnorenym volanim */
    { "f(-g(i))", { "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "(prazdny)", "i", "i -u", "i" } },
    /* 116. volania s && a || */
    { "f(i)&&g(i)||h(i)", { "(prazdny)", "(prazdny)", "(prazdny)", "i", "i", "i", "i", "i", "i i", "i i &&", "i i &&", "i i &&", "i i &&", "i i && i", "i i && i ||" } },
};

static const ast_case_t ast_tests[] = {
    /* ================= aritmetika a mena ================= */
    { "a", "a", "jeden identifikator" },
    { "a+b", "(a + b)", "scitanie" },
    { "a+b*c", "(a + (b * c))", "priorita" },
    { "a*b+c", "((a * b) + c)", "priorita zlava" },
    { "a-b-c", "((a - b) - c)", "lava asociativita" },
    { "x-(y-z)", "(x - (y - z))", "zatvorka vpravo" },
    { "(a+b)*(c-d)/e", "(((a + b) * (c - d)) / e)", "zatvorky a delenie" },
    { "a<b+c", "(a < (b + c))", "relacny" },
    { "5+x*2", "(5 + (x * 2))", "literaly" },
    { "-a", "(-a)", "unarne minus" },
    { "-a*b", "((-a) * b)", "unarne pred *" },
    { "a--b", "(a - (-b))", "binarne a unarne" },
    { "!(a<b)", "(!(a < b))", "negacia" },
    { "-(a+b)*-c", "((-(a + b)) * (-c))", "unarne na oboch stranach" },
    { "(alpha+beta)*gamma", "((alpha + beta) * gamma)", "dlhsie mena" },
    { "a&&b||c", "((a && b) || c)", "&& potom ||" },
    { "!a&&b", "((!a) && b)", "negacia pred &&" },
    { "a<b&&c>d", "((a < b) && (c > d))", "porovnania spojene &&" },
    /* ================= cleny a metody ================= */
    { "x.length", "x.length", "clen" },
    { "n.floor.toInt", "n.floor.toInt", "retazenie clenov" },
    { "(a+b).toString", "(a + b).toString", "clen na zatvorke" },
    { "-x.length", "(-x.length)", "clen ma prednost pred -" },
    { "a + b.length * 2", "(a + (b.length * 2))", "clen v strede" },
    { "x.twice", "x.twice", "bezparametricka metoda" },
    { "x.foo()", "x.foo()", "metoda s prazdnym zoznamom" },
    { "x.plus(12)", "x.plus(12)", "metoda s argumentom" },
    { "x.plus(y.length, 3).toString", "x.plus(y.length, 3).toString", "metoda, argumenty a retazenie" },
    { "a + x.plus(1) * 2", "(a + (x.plus(1) * 2))", "metoda v strede vyrazu" },
    { "s.length == 3", "(s.length == 3)", "clen v porovnani" },
    /* ================= volania funkcii ================= */
    { "f()", "f()", "bez argumentov" },
    { "f(a)", "f(a)", "jeden argument" },
    { "f(a+1, b)", "f((a + 1), b)", "viac argumentov" },
    { "2*factorial(readInt()+1)", "(2 * factorial((readInt() + 1)))", "vnorene volanie vo vyraze" },
    { "print(toStr(r + strLength(subStr(s, 1, 3))))", "print(toStr((r + strLength(subStr(s, 1, 3)))))", "hlboko vnorene volania" },
    { "plus(x, 12)", "plus(x, 12)", "funkcia vs metoda: bez prijemcu" },
    { "f(a).length", "f(a).length", "clen na vysledku volania" },
    { "-f(a)", "(-f(a))", "unarne pred volanim" },
    /* ================= funkcie: argumenty su vyrazy a volania su operandy ================= */
    { "f(a+b*c)", "f((a + (b * c)))", "priorita vnutri argumentu" },
    { "f(a, b+1, c*2)", "f(a, (b + 1), (c * 2))", "viac vyrazov ako argumenty" },
    { "f((a+b)*c, -d)", "f(((a + b) * c), (-d))", "zatvorky a unarne v argumentoch" },
    { "f(a<b, c&&d)", "f((a < b), (c && d))", "relacny a logicky argument" },
    { "f(x.length, s.plus(1))", "f(x.length, s.plus(1))", "clen a metoda ako argumenty" },
    { "f(g(a)+h(b))", "f((g(a) + h(b)))", "sucet dvoch volani ako argument" },
    { "f(g(a, b), h(c))", "f(g(a, b), h(c))", "dve vnorene volania ako argumenty" },
    { "f(g(h(k(a))))", "f(g(h(k(a))))", "stvornasobne vnorenie" },
    { "a + f(b) * c", "(a + (f(b) * c))", "volanie v strede vyrazu" },
    { "f(a) * g(b) + h(c)", "((f(a) * g(b)) + h(c))", "tri volania a priorita" },
    { "f(a) == g(b)", "(f(a) == g(b))", "porovnanie vysledkov volani" },
    { "-f(a) * 2", "((-f(a)) * 2)", "unarne minus na vysledku" },
    { "!f(a) && g(b)", "((!f(a)) && g(b))", "negacia a && s volaniami" },
    { "(f(a) + 1) * 2", "((f(a) + 1) * 2)", "volanie v zatvorke" },
    { "f(a).length", "f(a).length", "clen na vysledku volania" },
    { "f(a).plus(g(b))", "f(a).plus(g(b))", "metoda na vysledku volania" },
    { "f(()) + g()", "(f(()) + g())", "unit argument a prazdne volanie" },
    { "max(a, b) - min(c, d)", "(max(a, b) - min(c, d))", "rozdiel dvoch volani" },
    { "sum(1, 2, 3, 4, 5)", "sum(1, 2, 3, 4, 5)", "pat argumentov" },
    { "readInt() + readInt()", "(readInt() + readInt())", "dve volania bez argumentov" },
    { "toStr(x + 1).length", "toStr((x + 1)).length", "clen na volani s vyrazom" },
    { "print(toStr(a * b))", "print(toStr((a * b)))", "volanie ako argument volania" },
    { "f(a, g(b, h(c, d)), e)", "f(a, g(b, h(c, d)), e)", "vnorenie v strednom argumente" },
    { "f(-a, -b, !c)", "f((-a), (-b), (!c))", "unarne vo vsetkych argumentoch" },
    { "f(a.b.c)", "f(a.b.c)", "retazenie clenov ako argument" },
    { "f(a.b(c).d)", "f(a.b(c).d)", "metoda a clen ako argument" },
    { "x.f(y.g(z))", "x.f(y.g(z))", "metoda ako argument metody" },
    { "x.f(g(y))", "x.f(g(y))", "volanie ako argument metody" },
    { "f(x).g(y).h(z)", "f(x).g(y).h(z)", "retazenie metod na vysledku volania" },
    { "((f(a)))", "f(a)", "volanie v dvojitych zatvorkach" },
    { "f((a))", "f(a)", "argument v zatvorke" },
    { "f(((a + b)))", "f((a + b))", "argument v trojitych zatvorkach" },
    { "f(a) / g(b) - h(c) * k(d)", "((f(a) / g(b)) - (h(c) * k(d)))", "styri volania a priorita" },
    { "f(a, b) < g(c, d) && h(e)", "((f(a, b) < g(c, d)) && h(e))", "porovnanie a && s volaniami" },
    { "!(f(a) == g(b))", "(!(f(a) == g(b)))", "negacia porovnania volani" },
    { "f(if a then b else c)", "f((if a then b else c))", "if ako jediny argument" },
    { "f(a, if b < c then d else e)", "f(a, (if (b < c) then d else e))", "if ako posledny argument" },
    { "(if a then f(b) else g(c)) + 1", "((if a then f(b) else g(c)) + 1)", "volania vo vetvach if" },
    { "if f(a) then g(b) else h(c)", "(if f(a) then g(b) else h(c))", "volanie v podmienke if" },
    { "f(1 + 2 * 3)", "f((1 + (2 * 3)))", "literaly v argumente" },
    { "f(5) * 2", "(f(5) * 2)", "literal ako argument a nasobenie" },
    { "List(1, 2, 3)", "List(1, 2, 3)", "List ako volanie" },
    { "List(a + 1, b * 2).length", "List((a + 1), (b * 2)).length", "clen na List" },
    { "x.plus(f(1), g(2))", "x.plus(f(1), g(2))", "dve volania ako argumenty metody" },
    { "f(a) + f(a) + f(a)", "((f(a) + f(a)) + f(a))", "rovnake volania zlava" },
    { "f(g(a)).h(b)", "f(g(a)).h(b)", "metoda na vnorenom volani" },
    { "-x.f(a)", "(-x.f(a))", "unarne minus pred volanim metody" },
    { "f(x.length + y.length)", "f((x.length + y.length))", "sucet clenov ako argument" },
    { "f(a)-g(b)-h(c)", "((f(a) - g(b)) - h(c))", "lava asociativita s volaniami" },
    { "f(a)||g(b)&&h(c)", "(f(a) || (g(b) && h(c)))", "volania s || a &&" },
    { "f(a)*(g(b)+h(c))", "(f(a) * (g(b) + h(c)))", "zatvorka okolo volani" },
    { "f(g(a), g(b), g(c))", "f(g(a), g(b), g(c))", "tri vnorene volania" },
    /* ================= unit a if vyraz ================= */
    { "()", "()", "unit" },
    { "x == ()", "(x == ())", "porovnanie s unit" },
    { "if a < b then a else b", "(if (a < b) then a else b)", "if ako cely vyraz" },
    { "(if a then 1 else 2) + 3", "((if a then 1 else 2) + 3)", "if v zatvorke ako operand" },
    { "f(if a < b then a else b, 5)", "f((if (a < b) then a else b), 5)", "if ako argument" },
    { "if a then b + 1 else c * 2", "(if a then (b + 1) else (c * 2))", "vyrazy vo vetvach" },
    /* ================= chybne vyrazy: end_of_exp ma vratit NULL ================= */
    { "", NULL, "prazdny vyraz" },
    { "a+", NULL, "chyba pravy operand" },
    { "a + * b", NULL, "dva operatory za sebou" },
    { "(a", NULL, "neuzavreta zatvorka" },
    { "a b", NULL, "dva operandy za sebou" },
    { "x.(a)", NULL, "za bodkou zatvorka" },
    { "x.5", NULL, "za bodkou cislo" },
    { "a < b < c", NULL, "retazene porovnanie" },
    { "()+", NULL, "unit a chyba operand" },
    { "a.", NULL, "bodka na konci" },
    { ".a", NULL, "bodka na zaciatku" },
    { "f(a,)", NULL, "prazdny posledny argument" },
    { "f(,a)", NULL, "prazdny prvy argument" },
    { "f(a,,b)", NULL, "prazdny stredny argument" },
    { "f(,)", NULL, "iba ciarka" },
    { "f(a", NULL, "neuzavrete volanie" },
    { "f(a, b", NULL, "neuzavrete volanie s dvoma argumentmi" },
    { "g(f(a)", NULL, "neuzavrete vonkajsie volanie" },
    { "f((a)", NULL, "neuzavreta zatvorka v argumente" },
    { "f(a b)", NULL, "dva operandy v argumente" },
    { "f(a +)", NULL, "neuplny vyraz v argumente" },
    { "f(+)", NULL, "samotny operator ako argument" },
    { "5(a)", NULL, "volanie literalu" },
    { "(f)(a)", NULL, "volanie zatvorky" },
    { "f(a))", NULL, "nadbytocna zatvorka za volanim" },
    { "f(a)(b)", NULL, "dve zatvorky za sebou" },
    { "f(a)b", NULL, "operand za volanim" },
    { "f(a)g(b)", NULL, "volanie za volanim bez operatora" },
    { "a.f(", NULL, "neuzavreta metoda" },
    { "f(a.)", NULL, "bodka na konci argumentu" },
    { "f(.a)", NULL, "bodka na zaciatku argumentu" },
    { "x.f(a b)", NULL, "dva operandy v argumente metody" },
    { "f(a<b<c)", NULL, "retazene porovnanie v argumente" },
};

/* Podla specifikacie IFJ26 (priority z kap. 3 a 5.2). Overuju tabulku; ak zlyhaju, chyba je v prec_table. */
static const ast_case_t spec_tests[] = {
    { "a<b==c<d", "((a < b) == (c < d))", "== ma nizsiu prioritu ako <" },
    { "a==b<c", "(a == (b < c))", "== ma nizsiu prioritu ako <" },
    { "a||b&&c", "(a || (b && c))", "&& ma vyssiu prioritu ako ||" },
    { "(a&&b)", "(a && b)", "&& v zatvorke" },
    { "(a||b)&&c", "((a || b) && c)", "|| v zatvorke" },
    { "!(!a)", "(!(!a))", "dvojita negacia (prava asociativita)" },
    { "-(-a)", "(-(-a))", "dvojite unarne minus" },
};

/* ------------------------------------------------------------------ */
/* Spustenie testov                                                    */
/* ------------------------------------------------------------------ */

static int run_step_test(const void *arg)
{
    const step_case_t *tc = arg;
    alarm(TIMEOUT_SEC);
    tokenize(tc->text);

    stack s, s_postfix;
    precedence_init(&s);
    s_postfix_init(&s_postfix);

    char got[BUF], buf[BUF];
    bool ok = true;

    printf("na vstup islo:            %s\n", tc->text);
    for (int step = 0; step <= ntok; step++) {
        token_t t = (step < ntok) ? toks[step] : make_token(TOK_EOL);
        precedence_push(&s, &s_postfix, t);

        stack_to_str(&s_postfix, got, BUF);
        const char *exp = tc->after[step];
        bool step_ok = (exp != NULL && strcmp(got, exp) == 0);
        if (!step_ok) ok = false;

        token_to_text(t, buf, sizeof buf);
        printf("  krok %-2d %-8s ocakava: %-20s nachadza sa: %-20s %s\n",
               step + 1, buf, exp ? exp : "?", got, step_ok ? "" : "<-- ROZDIEL");
        if (!step_ok) {
            stack_to_str(&s, buf, BUF);
            printf("           precedencny zasobnik: %s\n", buf);
        }
        fflush(stdout);
    }
    printf("na s_postfix ocakava:     %s\n", tc->after[ntok]);
    printf("na s_postfix sa nachadza: %s\n", got);
    fflush(stdout);
    return ok ? 0 : 1;
}

static int run_ast_test(const void *arg)
{
    const ast_case_t *tc = arg;
    alarm(TIMEOUT_SEC);
    tokenize(tc->text);

    printf("na vstup islo:            %s   (%s)\n", tc->text[0] ? tc->text : "<prazdny>", tc->comment);
    fflush(stdout);

    ast_t *tree = parse_expression();
    bool consumed = (cur().name == TOK_EOF);

    char got[BUF] = "";
    char note[128] = "";
    if (tree == NULL || !consumed) {
        snprintf(got, BUF, "NULL");
        if (tree != NULL) {
            /* vyraz sice vratil strom, ale za nim zostali tokeny -> parser hlasi chybu */
            char rest[64];
            token_to_text(cur(), rest, sizeof rest);
            snprintf(note, sizeof note, "   (vyraz skoncil predcasne na '%s', parser hlasi chybu)", rest);
        }
    } else {
        tree_to_str(tree, got, BUF, 0);
    }

    const char *exp = tc->expected ? tc->expected : "NULL";
    bool ok = strcmp(got, exp) == 0;
    printf("strom ocakava:            %s\n", exp);
    printf("strom sa nachadza:        %s%s %s\n", got, note, ok ? "" : "<-- ROZDIEL");
    fflush(stdout);
    return ok ? 0 : 1;
}

static bool run_isolated(int (*fn)(const void *), const void *tc)
{
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0)
        exit(fn(tc));

    int status = 0;
    waitpid(pid, &status, 0);

    bool ok = false;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("VYSLEDOK: OK\n");
        ok = true;
    } else if (WIFEXITED(status)) {
        printf("VYSLEDOK: FAIL\n");
    } else if (WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM) {
        printf("VYSLEDOK: TIMEOUT (pravdepodobne nekonecny cyklus)\n");
    } else if (WIFSIGNALED(status)) {
        printf("VYSLEDOK: PAD (signal %d%s)\n", WTERMSIG(status),
               WTERMSIG(status) == SIGSEGV ? " - segfault" : "");
    }
    printf("---------------------------------------------------------------------------\n");
    return ok;
}

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

int main(void)
{
    int pstep = 0, past = 0, pspec = 0;

    printf("=========================== CAST 1: s_postfix po kazdom tokene ===========================\n");
    for (int k = 0; k < COUNT(step_tests); k++) {
        printf("TEST %d\n", k + 1);
        if (run_isolated(run_step_test, &step_tests[k])) pstep++;
    }

    printf("=========================== CAST 2: strom z end_of_exp ===================================\n");
    for (int k = 0; k < COUNT(ast_tests); k++) {
        printf("AST TEST %d\n", k + 1);
        if (run_isolated(run_ast_test, &ast_tests[k])) past++;
    }

    printf("=========================== CAST 3: priority podla specifikacie ==========================\n");
    for (int k = 0; k < COUNT(spec_tests); k++) {
        printf("SPEC TEST %d\n", k + 1);
        if (run_isolated(run_ast_test, &spec_tests[k])) pspec++;
    }

    printf("s_postfix:     %d / %d testov preslo\n", pstep, COUNT(step_tests));
    printf("AST:           %d / %d testov preslo\n", past, COUNT(ast_tests));
    printf("specifikacia:  %d / %d testov preslo\n", pspec, COUNT(spec_tests));
    return (pstep == COUNT(step_tests) && past == COUNT(ast_tests) && pspec == COUNT(spec_tests)) ? 0 : 1;
}
