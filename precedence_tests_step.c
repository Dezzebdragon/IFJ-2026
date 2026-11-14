/*
 * Zakladne testy precedencnej analyzy - kontrola PO KAZDOM TOKENE.
 *
 * Preklad (nazvy suborov uprav podla seba):
 *   gcc -std=c11 -Wall -Wextra -g precedence_tests_step.c precedence_table.c stack_precedence.c -o tests_step
 *
 * Kazdy test bezi v samostatnom procese (fork), takze pad (segfault)
 * alebo nekonecny cyklus v jednom teste nezastavi ostatne.
 *
 * PREDPOKLADY:
 *  - der_tree obsahuje vyraz v postfixovom poradi:
 *      E -> i       pushne id_identifier
 *      E -> E op E  pushne operator
 *      E -> (E)     nepushne nic
 *    Vypisuje sa od DNA po VRCHOL (v poradi pushovania).
 *  - Redukcia prebehne vo chvili, ked pride symbol s precedenciou '>'
 *    (teda este pred tym, nez sa novy symbol vlozi na zasobnik).
 *  - Koniec vyrazu sa oznami tokenom END_TOKEN, ktory sa ma v
 *    token_to_symbol mapovat na id_dollar.
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

/* Iba precedencna hlavicka - sama includuje lexer.h a stack_precedence.h */
#include "precedence_table.h"

#define END_TOKEN   TOK_EOL
#define TIMEOUT_SEC 2
#define MAX_STEPS   32
#define BUF         512

/* ------------------------------------------------------------------ */

static const char *sym_name(Symbols s)
{
    switch (s) {
    case id_positive:       return "+u";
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
    }
    return "?";
}

static const char *tok_str(tok_name_t t)
{
    switch (t) {
    case TOK_ID:         return "TOK_ID";
    case TOK_PLUS:       return "TOK_PLUS";
    case TOK_MINUS:      return "TOK_MINUS";
    case TOK_STAR:       return "TOK_STAR";
    case TOK_DIV:        return "TOK_DIV";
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

static token_t make_token(tok_name_t name)
{
    token_t t;
    memset(&t, 0, sizeof t);
    t.name = name;
    return t;
}

/* Zasobnik -> text, od dna po vrchol, napr. "i i +" alebo "(prazdny)". */
static void stack_to_str(stack *st, char *out, size_t size)
{
    Symbols tmp[256];
    int n = 0;
    for (stack_el *e = st->top; e != NULL && n < 256; e = e->next)
        tmp[n++] = e->data;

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

/* ------------------------------------------------------------------ */
/* Testy: vstupne tokeny + ocakavany obsah der_tree po kazdom kroku.   */
/* Posledny krok je vzdy END_TOKEN.                                    */
/* ------------------------------------------------------------------ */

#define TEND ((tok_name_t)-1)

typedef struct {
    const char *text;
    tok_name_t  tokens[MAX_STEPS];
    const char *after[MAX_STEPS + 1];  /* der_tree po kazdom tokene, posledny = po END_TOKEN */
} test_case_t;

static const test_case_t tests[] = {
    /* 1. jeden operand */
    { "i",
      { TOK_ID, TEND },
      { "(prazdny)",
        "i" } },

    /* 2. jedna operacia */
    { "i+i",
      { TOK_ID, TOK_PLUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",            /* i > +  ->  E -> i */
        "i",
        "i i +" } },    /* $: E -> i, potom E -> E + E */

    /* 3. ina operacia */
    { "i*i",
      { TOK_ID, TOK_STAR, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i *" } },

    /* 4. priorita: * ma prednost, + caka do konca */
    { "i+i*i",
      { TOK_ID, TOK_PLUS, TOK_ID, TOK_STAR, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i",          /* i > *  ->  E -> i;  + < *  -> shift */
        "i i",
        "i i i * +" } },

    /* 5. priorita: * sa zredukuje uz pri prichode + */
    { "i*i+i",
      { TOK_ID, TOK_STAR, TOK_ID, TOK_PLUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i *",        /* i > +, potom * > +  -> dve redukcie za sebou */
        "i i *",
        "i i * i +" } },

    /* 6. lava asociativita */
    { "i-i-i",
      { TOK_ID, TOK_MINUS, TOK_ID, TOK_MINUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i -",        /* i > -, potom - > -  */
        "i i -",
        "i i - i -" } },

    /* 7. zatvorky okolo operandu */
    { "(i)",
      { TOK_L_PARENTH, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",            /* i > )  ->  E -> i;  ( = )  -> shift */
        "i" } },        /* ) > $  ->  E -> (E), nic sa nepushne */

    /* 8. zatvorky menia prioritu */
    { "(i+i)*i",
      { TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_ID, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i +",        /* i > ),  + > ),  potom ( = ) */
        "i i +",        /* ) > *  ->  E -> (E) */
        "i i +",
        "i i + i *" } },

    /* 9. relacny operator */
    { "i<i",
      { TOK_ID, TOK_LESS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i <" } },

    /* 10. relacny operator ma najnizsiu prioritu */
    { "i+i==i",
      { TOK_ID, TOK_PLUS, TOK_ID, TOK_EQUALS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i +",        /* i > ==, potom + > == */
        "i i +",
        "i i + i ==" } },

    /* ================= zlozitejsie vyrazy ================= */

    /* 11. * a / maju rovnaku prioritu, lava asociativita */
    { "i*i/i",
      { TOK_ID, TOK_STAR, TOK_ID, TOK_DIV, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i *",
        "i i *",
        "i i * i /" } },

    /* 12. - a + maju rovnaku prioritu, lava asociativita */
    { "i-i+i",
      { TOK_ID, TOK_MINUS, TOK_ID, TOK_PLUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i -",
        "i i -",
        "i i - i +" } },

    /* 13. * v strede, + a - zlava */
    { "i+i*i-i",
      { TOK_ID, TOK_PLUS, TOK_ID, TOK_STAR, TOK_ID, TOK_MINUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i",
        "i i",
        "i i i * +",
        "i i i * +",
        "i i i * + i -" } },

    /* 14. dva sucinny scitane */
    { "i*i+i*i",
      { TOK_ID, TOK_STAR, TOK_ID, TOK_PLUS, TOK_ID, TOK_STAR, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i *",
        "i i *",
        "i i * i",
        "i i * i",
        "i i * i i * +" } },

    /* 15. zmes vsetkych styroch operatorov */
    { "i/i-i*i/i",
      { TOK_ID, TOK_DIV, TOK_ID, TOK_MINUS, TOK_ID, TOK_STAR, TOK_ID, TOK_DIV, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i /",
        "i i /",
        "i i / i",
        "i i / i",
        "i i / i i *",
        "i i / i i *",
        "i i / i i * i / -" } },

    /* 16. zmes, sucin a podiel v strede */
    { "i-i*i/i+i",
      { TOK_ID, TOK_MINUS, TOK_ID, TOK_STAR, TOK_ID, TOK_DIV, TOK_ID, TOK_PLUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i",
        "i i",
        "i i i *",
        "i i i *",
        "i i i * i / -",
        "i i i * i / -",
        "i i i * i / - i +" } },

    /* 17. dvojite zatvorky okolo operandu */
    { "((i))",
      { TOK_L_PARENTH, TOK_L_PARENTH, TOK_ID, TOK_R_PARENTH, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i" } },

    /* 18. zatvorka vpravo */
    { "i*(i+i)",
      { TOK_ID, TOK_STAR, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i",
        "i i",
        "i i",
        "i i i +",
        "i i i + *" } },

    /* 19. zatvorka meni asociativitu */
    { "i-(i-i)",
      { TOK_ID, TOK_MINUS, TOK_L_PARENTH, TOK_ID, TOK_MINUS, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i",
        "i i",
        "i i",
        "i i i -",
        "i i i - -" } },

    /* 20. dve zatvorky vedla seba */
    { "(i+i)*(i-i)",
      { TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_L_PARENTH, TOK_ID, TOK_MINUS, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i +",
        "i i +",
        "i i +",
        "i i +",
        "i i + i",
        "i i + i",
        "i i + i i -",
        "i i + i i - *" } },

    /* 21. vnorene zatvorky */
    { "((i+i)*i)/i",
      { TOK_L_PARENTH, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_ID, TOK_R_PARENTH, TOK_DIV, TOK_ID, TEND },
      { "(prazdny)",
        "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i +",
        "i i +",
        "i i +",
        "i i + i *",
        "i i + i *",
        "i i + i *",
        "i i + i * i /" } },

    /* 22. hlboko vnorene zatvorky v strede vyrazu */
    { "i*(i+(i-i))/i",
      { TOK_ID, TOK_STAR, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_L_PARENTH, TOK_ID, TOK_MINUS, TOK_ID, TOK_R_PARENTH, TOK_R_PARENTH, TOK_DIV, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i",
        "i i",
        "i i",
        "i i",
        "i i i",
        "i i i",
        "i i i i -",
        "i i i i - +",
        "i i i i - + *",
        "i i i i - + *",
        "i i i i - + * i /" } },

    /* 23. trojite zatvorky okolo operacie */
    { "(((i+i)))",
      { TOK_L_PARENTH, TOK_L_PARENTH, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_R_PARENTH, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i +",
        "i i +",
        "i i +",
        "i i +" } },

    /* 24. relacny > */
    { "i>i",
      { TOK_ID, TOK_GREATER, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i >" } },

    /* 25. relacny <= */
    { "i<=i",
      { TOK_ID, TOK_LESS_EQ, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i <=" } },

    /* 26. relacny >= */
    { "i>=i",
      { TOK_ID, TOK_GREATER_EQ, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i >=" } },

    /* 27. relacny != */
    { "i!=i",
      { TOK_ID, TOK_NOT_EQ, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i !=" } },

    /* 28. relacny vlavo, aritmetika vpravo */
    { "i<=i+i",
      { TOK_ID, TOK_LESS_EQ, TOK_ID, TOK_PLUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i",
        "i i",
        "i i i + <=" } },

    /* 29. aritmetika na oboch stranach > */
    { "i*i>i-i",
      { TOK_ID, TOK_STAR, TOK_ID, TOK_GREATER, TOK_ID, TOK_MINUS, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i *",
        "i i *",
        "i i * i",
        "i i * i",
        "i i * i i - >" } },

    /* 30. aritmetika na oboch stranach != */
    { "i-i!=i/i",
      { TOK_ID, TOK_MINUS, TOK_ID, TOK_NOT_EQ, TOK_ID, TOK_DIV, TOK_ID, TEND },
      { "(prazdny)",
        "i",
        "i",
        "i i -",
        "i i -",
        "i i - i",
        "i i - i",
        "i i - i i / !=" } },

    /* 31. relacny operator v zatvorke */
    { "(i<i)",
      { TOK_L_PARENTH, TOK_ID, TOK_LESS, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i <",
        "i i <" } },

    /* 32. zatvorky na oboch stranach == */
    { "(i+i)*i==i-(i/i)",
      { TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_ID, TOK_EQUALS, TOK_ID, TOK_MINUS, TOK_L_PARENTH, TOK_ID, TOK_DIV, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i +",
        "i i +",
        "i i +",
        "i i + i *",
        "i i + i *",
        "i i + i * i",
        "i i + i * i",
        "i i + i * i",
        "i i + i * i i",
        "i i + i * i i",
        "i i + i * i i i /",
        "i i + i * i i i / - ==" } },

    /* 33. povodny zlozity vyraz */
    { "(i+i*i)-i/i >= i-i-i",
      { TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_STAR, TOK_ID, TOK_R_PARENTH, TOK_MINUS, TOK_ID, TOK_DIV, TOK_ID, TOK_GREATER_EQ, TOK_ID, TOK_MINUS, TOK_ID, TOK_MINUS, TOK_ID, TEND },
      { "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i",
        "i i",
        "i i i * +",
        "i i i * +",
        "i i i * +",
        "i i i * + i",
        "i i i * + i",
        "i i i * + i i / -",
        "i i i * + i i / -",
        "i i i * + i i / - i",
        "i i i * + i i / - i",
        "i i i * + i i / - i i -",
        "i i i * + i i / - i i -",
        "i i i * + i i / - i i - i - >=" } },

    /* 34. najzlozitejsi: vnorene zatvorky a vsetky urovne priority */
    { "((i-i)*(i+i)/i)<(i+i)*(i-i*i)",
      { TOK_L_PARENTH, TOK_L_PARENTH, TOK_ID, TOK_MINUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_DIV, TOK_ID, TOK_R_PARENTH, TOK_LESS, TOK_L_PARENTH, TOK_ID, TOK_PLUS, TOK_ID, TOK_R_PARENTH, TOK_STAR, TOK_L_PARENTH, TOK_ID, TOK_MINUS, TOK_ID, TOK_STAR, TOK_ID, TOK_R_PARENTH, TEND },
      { "(prazdny)",
        "(prazdny)",
        "(prazdny)",
        "i",
        "i",
        "i i -",
        "i i -",
        "i i -",
        "i i -",
        "i i - i",
        "i i - i",
        "i i - i i +",
        "i i - i i + *",
        "i i - i i + *",
        "i i - i i + * i /",
        "i i - i i + * i /",
        "i i - i i + * i /",
        "i i - i i + * i /",
        "i i - i i + * i / i",
        "i i - i i + * i / i",
        "i i - i i + * i / i i +",
        "i i - i i + * i / i i +",
        "i i - i i + * i / i i +",
        "i i - i i + * i / i i +",
        "i i - i i + * i / i i + i",
        "i i - i i + * i / i i + i",
        "i i - i i + * i / i i + i i",
        "i i - i i + * i / i i + i i",
        "i i - i i + * i / i i + i i i * -",
        "i i - i i + * i / i i + i i i * - * <" } },
};

/* ------------------------------------------------------------------ */

/* Bezi v detskom procese. Vrati 0 = OK, 1 = FAIL. */
static int run_test(const test_case_t *tc)
{
    alarm(TIMEOUT_SEC);

    stack s, der_tree;
    precedence_init(&s);
    stack_init(&der_tree);   /* der_tree musi byt inicializovany, inak je top nahodny */

    char got[BUF], prec[BUF];
    bool ok = true;
    int step = 0;

    printf("na vstup islo:            %s\n", tc->text);

    for (;; step++) {
        bool is_end = (tc->tokens[step] == TEND);
        tok_name_t t = is_end ? END_TOKEN : tc->tokens[step];

        precedence_push(&s, &der_tree, make_token(t));

        stack_to_str(&der_tree, got, BUF);
        const char *exp = tc->after[step];
        bool step_ok = (exp != NULL && strcmp(got, exp) == 0);
        if (!step_ok) ok = false;

        printf("  krok %-2d %-15s ocakava: %-14s nachadza sa: %-14s %s\n",
               step + 1, tok_str(t), exp ? exp : "?", got, step_ok ? "" : "<-- ROZDIEL");
        if (!step_ok) {
            stack_to_str(&s, prec, BUF);
            printf("          precedencny zasobnik: %s\n", prec);
        }
        fflush(stdout);

        if (is_end) break;
    }

    printf("na der_tree ocakava:      %s\n", tc->after[step]);
    printf("na der_tree sa nachadza:  %s\n", got);

    stack_dispose(&s);
    stack_dispose(&der_tree);
    fflush(stdout);
    return ok ? 0 : 1;
}

int main(void)
{
    int total = (int)(sizeof tests / sizeof tests[0]);
    int passed = 0;

    printf("---------------------------------------------------------------------------\n");
    for (int k = 0; k < total; k++) {
        printf("TEST %d\n", k + 1);
        fflush(stdout);

        pid_t pid = fork();
        if (pid == 0)
            exit(run_test(&tests[k]));

        int status = 0;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            printf("VYSLEDOK: OK\n");
            passed++;
        } else if (WIFEXITED(status)) {
            printf("VYSLEDOK: FAIL\n");
        } else if (WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM) {
            printf("VYSLEDOK: TIMEOUT (pravdepodobne nekonecny cyklus)\n");
        } else if (WIFSIGNALED(status)) {
            printf("VYSLEDOK: PAD (signal %d%s)\n", WTERMSIG(status),
                   WTERMSIG(status) == SIGSEGV ? " - segfault" : "");
        }
        printf("---------------------------------------------------------------------------\n");
    }

    printf("SPOLU: %d / %d testov preslo\n", passed, total);
    return passed == total ? 0 : 1;
}
