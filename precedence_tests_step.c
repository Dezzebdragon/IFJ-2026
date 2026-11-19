/*
 * Testy precedencnej analyzy a stavby AST.
 *
 * Preklad (nazvy suborov uprav podla seba):
 *   gcc -std=c11 -Wall -Wextra -g precedence_tests_step.c precedence_table.c stack_precedence.c ast.c -o tests_step
 *
 * CAST 1 - s_postfix po kazdom tokene (precedence_push):
 *   - s_postfix obsahuje vyraz v postfixe, vypisuje sa od DNA po VRCHOL,
 *   - kazdy operand (identifikator aj literal) sa vypise ako "i",
 *   - unarne minus ako "-u", negacia ako "!",
 *   - koniec vyrazu sa posle tokenom TOK_EOL.
 *
 * CAST 2 - strom z end_of_exp:
 *   - tokeny sa poslu cez precedence_push, potom sa zavola end_of_exp
 *     (ta si koncovy token posle sama),
 *   - strom sa vypise so zatvorkami okolo kazdej operacie, napr.
 *     a+b*c  ->  (a + (b * c)),   -a  ->  (-a),   !a  ->  (!a),
 *   - identifikator sa vypise svojim menom, celociselny literal hodnotou,
 *   - pri chybnom vyraze ma end_of_exp vratit NULL.
 *
 * Vstup sa zapisuje ako text: pismena = TOK_ID (meno sa ulozi do tokenu),
 * cisla = TOK_INT_LIT, operatory a zatvorky = prislusne tokeny.
 *
 * Kazdy test bezi v samostatnom procese (fork), takze pad alebo
 * nekonecny cyklus v jednom teste nezastavi ostatne.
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

#define END_TOKEN   TOK_EOL
#define TIMEOUT_SEC 2
#define MAX_TOKENS  64
#define BUF         1024

/* ------------------------------------------------------------------ */
/* Vypis symbolov a tokenov                                            */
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
    case id_greater_than:   return ">";
    case id_greater_equal:  return ">=";
    case id_less_than:      return "<";
    case id_less_equal:     return "<=";
    case id_equal:          return "==";
    case id_not_equal:      return "!=";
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

static const char *tok_str(tok_name_t t)
{
    switch (t) {
    case TOK_ID:         return "TOK_ID";
    case TOK_INT_LIT:    return "TOK_INT_LIT";
    case TOK_PLUS:       return "TOK_PLUS";
    case TOK_MINUS:      return "TOK_MINUS";
    case TOK_STAR:       return "TOK_STAR";
    case TOK_DIV:        return "TOK_DIV";
    case TOK_NOT:        return "TOK_NOT";
    case TOK_L_PARENTH:  return "TOK_L_PARENTH";
    case TOK_R_PARENTH:  return "TOK_R_PARENTH";
    case TOK_LESS:       return "TOK_LESS";
    case TOK_GREATER:    return "TOK_GREATER";
    case TOK_LESS_EQ:    return "TOK_LESS_EQ";
    case TOK_GREATER_EQ: return "TOK_GREATER_EQ";
    case TOK_EQUALS:     return "TOK_EQUALS";
    case TOK_NOT_EQ:     return "TOK_NOT_EQ";
    case TOK_EOL:        return "TOK_EOL";
    case TOK_EOF:        return "TOK_EOF";
    default:             return "TOK_?";
    }
}

/* operator v AST je tok_name_t */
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
    default:             return "?op";
    }
}

/* ------------------------------------------------------------------ */
/* Tvorba tokenov z textu                                              */
/* ------------------------------------------------------------------ */

static token_t make_token(tok_name_t name)
{
    token_t t;
    memset(&t, 0, sizeof t);
    t.name = name;
    return t;
}

static token_t make_id(const char *start, size_t len)
{
    token_t t = make_token(TOK_ID);
    t.value.s.data = malloc(len + 1);
    if (t.value.s.data == NULL) { perror("malloc"); exit(3); }
    memcpy(t.value.s.data, start, len);
    t.value.s.data[len] = '\0';
    t.value.s.length = len;
    t.value.s.allocated = len + 1;
    return t;
}

/* Prevedie text na tokeny. Vrati pocet tokenov. */
static int tokenize(const char *expr, token_t *out, int max)
{
    int n = 0;
    const char *p = expr;
    while (*p && n < max) {
        if (*p == ' ') { p++; continue; }
        if (isalpha((unsigned char)*p) || *p == '_') {
            const char *st = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            /* samotne 'i' v testoch casti 1 je tiez identifikator s menom "i" */
            out[n++] = make_id(st, (size_t)(p - st));
            continue;
        }
        if (isdigit((unsigned char)*p)) {
            int v = 0;
            while (isdigit((unsigned char)*p)) v = v * 10 + (*p++ - '0');
            out[n] = make_token(TOK_INT_LIT);
            out[n++].value.i = v;
            continue;
        }
        tok_name_t t;
        if      (p[0] == '<' && p[1] == '=') { t = TOK_LESS_EQ;    p += 2; }
        else if (p[0] == '>' && p[1] == '=') { t = TOK_GREATER_EQ; p += 2; }
        else if (p[0] == '=' && p[1] == '=') { t = TOK_EQUALS;     p += 2; }
        else if (p[0] == '!' && p[1] == '=') { t = TOK_NOT_EQ;     p += 2; }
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
            default:
                fprintf(stderr, "tokenize: neznamy znak '%c' v \"%s\"\n", *p, expr);
                exit(2);
            }
            p++;
        }
        out[n++] = make_token(t);
    }
    return n;
}

static void print_tokens(const token_t *t, int n, bool with_end)
{
    printf("                          ");
    for (int k = 0; k < n; k++) {
        printf("%s", tok_str(t[k].name));
        if (t[k].name == TOK_ID)      printf("(%s)", t[k].value.s.data);
        if (t[k].name == TOK_INT_LIT) printf("(%d)", t[k].value.i);
        printf(" ");
    }
    if (with_end) printf("%s", tok_str(END_TOKEN));
    printf("\n");
}

/* ------------------------------------------------------------------ */
/* Vypis zasobnika a stromu                                            */
/* ------------------------------------------------------------------ */

/* Zasobnik -> text, od dna po vrchol, napr. "i i +" alebo "(prazdny)". */
static void stack_to_str(stack *st, char *out, size_t size)
{
    Symbols tmp[512];
    int n = 0;
    for (stack_el *e = st->top; e != NULL && n < 512; e = e->next)
        tmp[n++] = e->symbol;

    out[0] = '\0';
    if (n == 0) {
        snprintf(out, size, "(prazdny)");
        return;
    }
    for (int k = n - 1; k >= 0; k--) {
        strncat(out, sym_name(tmp[k]), size - strlen(out) - 1);
        if (k > 0)
            strncat(out, " ", size - strlen(out) - 1);
    }
}

static void append(char *out, size_t size, const char *s)
{
    strncat(out, s, size - strlen(out) - 1);
}

/* Strom -> text so zatvorkami okolo kazdej operacie. */
static void tree_to_str(const ast_t *n, char *out, size_t size, int depth)
{
    char num[32];
    if (depth > 200) { append(out, size, "<PRILIS HLBOKY STROM>"); return; }
    if (n == NULL) { append(out, size, "NULL"); return; }

    switch (n->kind) {
    case AST_ID:
        append(out, size, n->name ? n->name : "<ID bez mena>");
        break;
    case AST_LITERAL:
        snprintf(num, sizeof num, "%d", n->as.literal.value.i);
        append(out, size, num);
        break;
    case AST_UNOP:
        append(out, size, "(");
        append(out, size, n->as.unop.op == TOK_MINUS ? "-" : op_str(n->as.unop.op));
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
    default:
        snprintf(num, sizeof num, "<kind %d>", (int)n->kind);
        append(out, size, num);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Testovacie pripady                                                  */
/* ------------------------------------------------------------------ */

typedef struct {
    const char *text;
    const char *after[MAX_TOKENS + 1];   /* s_postfix po kazdom tokene, posledny = po TOK_EOL */
} step_case_t;

typedef struct {
    const char *text;
    const char *expected;   /* NULL = end_of_exp ma vratit NULL (chybny vyraz) */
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
    /* 10. relacny ma najnizsiu prioritu */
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
};

static const ast_case_t ast_tests[] = {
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
    /* chybne vyrazy: end_of_exp ma vratit NULL */
    { "", NULL, "prazdny vyraz" },
    { "a+", NULL, "chyba pravy operand" },
    { "(a", NULL, "neuzavreta zatvorka" },
    { "a)", NULL, "nadbytocna zatvorka" },
    { "a b", NULL, "dva operandy za sebou" },
    { "a+*b", NULL, "dva operatory za sebou" },
    { "()", NULL, "prazdne zatvorky" },
    { "a<b<c", NULL, "retazene porovnanie" },
};

/* ------------------------------------------------------------------ */
/* Spustenie testov (v detskom procese)                                */
/* ------------------------------------------------------------------ */

static int run_step_test(const step_case_t *tc)
{
    alarm(TIMEOUT_SEC);

    token_t toks[MAX_TOKENS];
    int ntok = tokenize(tc->text, toks, MAX_TOKENS);

    stack s, s_postfix;
    precedence_init(&s);
    s_postfix_init(&s_postfix);

    char got[BUF], prec[BUF];
    bool ok = true;

    printf("na vstup islo:            %s\n", tc->text);
    print_tokens(toks, ntok, true);

    for (int step = 0; step <= ntok; step++) {
        token_t t = (step < ntok) ? toks[step] : make_token(END_TOKEN);
        precedence_push(&s, &s_postfix, t);

        stack_to_str(&s_postfix, got, BUF);
        const char *exp = tc->after[step];
        bool step_ok = (exp != NULL && strcmp(got, exp) == 0);
        if (!step_ok) ok = false;

        printf("  krok %-2d %-15s ocakava: %-16s nachadza sa: %-16s %s\n",
               step + 1, tok_str(t.name), exp ? exp : "?", got, step_ok ? "" : "<-- ROZDIEL");
        if (!step_ok) {
            stack_to_str(&s, prec, BUF);
            printf("          precedencny zasobnik: %s\n", prec);
        }
        fflush(stdout);
    }

    printf("na s_postfix ocakava:     %s\n", tc->after[ntok]);
    printf("na s_postfix sa nachadza: %s\n", got);
    fflush(stdout);
    return ok ? 0 : 1;
}

static int run_ast_test(const ast_case_t *tc)
{
    alarm(TIMEOUT_SEC);

    token_t toks[MAX_TOKENS];
    int ntok = tokenize(tc->text, toks, MAX_TOKENS);

    stack s, s_postfix;
    precedence_init(&s);
    s_postfix_init(&s_postfix);

    printf("na vstup islo:            %s   (%s)\n", tc->text[0] ? tc->text : "<prazdny>", tc->comment);
    print_tokens(toks, ntok, false);
    fflush(stdout);

    for (int k = 0; k < ntok; k++)
        precedence_push(&s, &s_postfix, toks[k]);

    ast_t *tree = end_of_exp(&s, &s_postfix);

    char got[BUF] = "";
    if (tree == NULL) snprintf(got, BUF, "NULL");
    else tree_to_str(tree, got, BUF, 0);

    const char *exp = tc->expected ? tc->expected : "NULL";
    bool ok = strcmp(got, exp) == 0;

    printf("strom ocakava:            %s\n", exp);
    printf("strom sa nachadza:        %s %s\n", got, ok ? "" : "<-- ROZDIEL");
    if (!ok) {
        char buf[BUF];
        stack_to_str(&s, buf, BUF);
        printf("          precedencny zasobnik po end_of_exp: %s\n", buf);
        stack_to_str(&s_postfix, buf, BUF);
        printf("          s_postfix po end_of_exp:            %s\n", buf);
    }
    fflush(stdout);
    return ok ? 0 : 1;
}

/* Spusti test vo vlastnom procese a vypise vysledok. Vrati true pri OK. */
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

static int step_wrapper(const void *tc) { return run_step_test((const step_case_t *)tc); }
static int ast_wrapper(const void *tc)  { return run_ast_test((const ast_case_t *)tc); }

int main(void)
{
    int nstep = (int)(sizeof step_tests / sizeof step_tests[0]);
    int nast  = (int)(sizeof ast_tests / sizeof ast_tests[0]);
    int pstep = 0, past = 0;

    printf("=========================== CAST 1: s_postfix ===========================\n");
    for (int k = 0; k < nstep; k++) {
        printf("TEST %d\n", k + 1);
        if (run_isolated(step_wrapper, &step_tests[k])) pstep++;
    }

    printf("=========================== CAST 2: AST =================================\n");
    for (int k = 0; k < nast; k++) {
        printf("AST TEST %d\n", k + 1);
        if (run_isolated(ast_wrapper, &ast_tests[k])) past++;
    }

    printf("s_postfix: %d / %d testov preslo\n", pstep, nstep);
    printf("AST:       %d / %d testov preslo\n", past, nast);
    return (pstep == nstep && past == nast) ? 0 : 1;
}
