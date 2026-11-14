/*
 * tree_helpers.h - pomocne funkcie pre testy stromu, zasobnika a tabulky.
 *
 * POZOR: neincluduje sym_tree.h (hlavicky zatial nemaju guardy).
 * Musi sa includovat AZ ZA hlavickou tabulky, ktora definuje tnode a tdata.
 */
#ifndef TREE_HELPERS_H
#define TREE_HELPERS_H

#include <string.h>

/* tdata s danym druhom symbolu a typom, ostatne polia vynulovane */
static inline tdata mk_data(sym_kind_t kind, type_t *type)
{
    tdata d;
    memset(&d, 0, sizeof d);
    d.kind = kind;
    d.type = type;
    return d;
}

/* ma symbol ocakavany druh a druh typu? */
static inline bool data_is(const tdata *d, sym_kind_t kind, type_kind_t tk)
{
    return d != NULL && d->kind == kind && d->type != NULL && d->type->type_kind == tk;
}

/* vlozi symbol do stromu: vytvori typ, vlozi, svoj typ uvolni (strom ma kopiu) */
static inline void tree_ins(tnode **root, char *k, sym_kind_t kind, type_kind_t tk)
{
    type_t *t = type_create(tk);
    *root = sym_tree_insert(*root, k, mk_data(kind, t));
    type_free(t);
}

static inline int tree_count(tnode *t)
{
    return t ? 1 + tree_count(t->l_ptr) + tree_count(t->r_ptr) : 0;
}

/* skutocna vyska (prazdny strom = 0, list = 1) */
static inline int tree_real_height(tnode *t)
{
    if (!t) return 0;
    int l = tree_real_height(t->l_ptr), r = tree_real_height(t->r_ptr);
    return 1 + (l > r ? l : r);
}

static inline bool tree_is_bst(tnode *t, const char *lo, const char *hi)
{
    if (!t) return true;
    if (lo && strcmp(t->key, lo) <= 0) return false;
    if (hi && strcmp(t->key, hi) >= 0) return false;
    return tree_is_bst(t->l_ptr, lo, t->key) && tree_is_bst(t->r_ptr, t->key, hi);
}

static inline bool tree_is_avl(tnode *t)
{
    if (!t) return true;
    int d = tree_real_height(t->l_ptr) - tree_real_height(t->r_ptr);
    return d >= -1 && d <= 1 && tree_is_avl(t->l_ptr) && tree_is_avl(t->r_ptr);
}

/* ulozene height sedi so skutocnou vyskou (s konstantnym posunom) */
static inline bool tree_heights_rec(tnode *t, int off)
{
    if (!t) return true;
    if (t->height - tree_real_height(t) != off) return false;
    return tree_heights_rec(t->l_ptr, off) && tree_heights_rec(t->r_ptr, off);
}

static inline bool tree_heights_consistent(tnode *t)
{
    return !t || tree_heights_rec(t, t->height - tree_real_height(t));
}

static inline bool tree_valid(tnode *t)
{
    return tree_is_bst(t, NULL, NULL) && tree_is_avl(t) && tree_heights_consistent(t);
}

#endif
