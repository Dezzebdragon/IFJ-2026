/*
Project: IFJ/IAL interpret
Tests (this file) was generated via Claude AI
*/
/*
 * test_utils.h - minimalisticky testovaci framework + pomocne funkcie
 * pre kontrolu stromu (BST poradie, AVL vyvazenost, konzistencia height).
 */
#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdio.h>
#include <string.h>
#include "symtable.h"

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        checks_run++;                                                      \
        if (!(cond)) {                                                     \
            checks_failed++;                                               \
            fprintf(stderr, "    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                  \
    } while (0)

#define RUN(fn)                                                            \
    do {                                                                   \
        int before_ = checks_failed;                                       \
        fn();                                                              \
        printf("%s %s\n", checks_failed == before_ ? "[ OK ]" : "[FAIL]", #fn); \
    } while (0)

#define SUMMARY()                                                          \
    (printf("\n%d kontrol, %d zlyhalo\n", checks_run, checks_failed),      \
     checks_failed ? 1 : 0)

static inline tdata mk(symbol kind, bool defined, int params)
{
    tdata d;
    d.kind = kind;
    d.defined = defined;
    d.params = params;
    return d;
}

static inline bool data_eq(const tdata *a, tdata b)
{
    return a != NULL && a->kind == b.kind && a->defined == b.defined && a->params == b.params;
}

/* pocet uzlov v strome */
static inline int tree_count(tnode *t)
{
    return t ? 1 + tree_count(t->lPtr) + tree_count(t->rPtr) : 0;
}

/* skutocna vyska spocitana rekurzivne (prazdny strom = 0, list = 1) */
static inline int tree_real_height(tnode *t)
{
    if (!t) return 0;
    int l = tree_real_height(t->lPtr), r = tree_real_height(t->rPtr);
    return 1 + (l > r ? l : r);
}

/* BST vlastnost: vsetky kluce v l < key < vsetky kluce v r (striktne) */
static inline bool tree_is_bst(tnode *t, const char *lo, const char *hi)
{
    if (!t) return true;
    if (lo && strcmp(t->key, lo) <= 0) return false;
    if (hi && strcmp(t->key, hi) >= 0) return false;
    return tree_is_bst(t->lPtr, lo, t->key) && tree_is_bst(t->rPtr, t->key, hi);
}

/* AVL vlastnost: |h(l) - h(r)| <= 1 v kazdom uzle */
static inline bool tree_is_avl(tnode *t)
{
    if (!t) return true;
    int d = tree_real_height(t->lPtr) - tree_real_height(t->rPtr);
    return d >= -1 && d <= 1 && tree_is_avl(t->lPtr) && tree_is_avl(t->rPtr);
}

/*
 * Ulozene t->height musi sediet so skutocnou vyskou. Nevieme, ci tvoja
 * konvencia je list = 0 alebo list = 1, preto kontrolujeme iba to, ze
 * rozdiel (ulozena - skutocna) je vo vsetkych uzloch rovnaky.
 */
static inline bool tree_heights_consistent_rec(tnode *t, int offset)
{
    if (!t) return true;
    if (t->height - tree_real_height(t) != offset) return false;
    return tree_heights_consistent_rec(t->lPtr, offset) &&
           tree_heights_consistent_rec(t->rPtr, offset);
}

static inline bool tree_heights_consistent(tnode *t)
{
    if (!t) return true;
    return tree_heights_consistent_rec(t, t->height - tree_real_height(t));
}

static inline bool tree_valid(tnode *t)
{
    return tree_is_bst(t, NULL, NULL) && tree_is_avl(t) && tree_heights_consistent(t);
}

#endif
