/*
Project: IFJ/IAL interpret
Tests (this file) was generated via Claude AI
*/


#include "test_utils.h"

static void test_init_empty(void)
{
    tnode *root = (tnode *)0x1; /* zamerne "smeti", init ich musi prepisat */
    sym_tree_init(&root);
    CHECK(root == NULL);
    CHECK(sym_tree_search(root, "x") == NULL);
    CHECK(sym_tree_min(root) == NULL);
}

static void test_create_node(void)
{
    tnode *n = sym_create_node("abc", mk(VAR, true, 0));
    CHECK(n != NULL);
    if (!n) return;
    CHECK(strcmp(n->key, "abc") == 0);
    CHECK(data_eq(&n->data, mk(VAR, true, 0)));
    CHECK(n->lPtr == NULL);
    CHECK(n->rPtr == NULL);
    sym_tree_dispose(&n);
    CHECK(n == NULL);
}

static void test_insert_single(void)
{
    tnode *root;
    sym_tree_init(&root);
    root = sym_insert(root, "main", mk(FUNCT, false, 0));
    CHECK(root != NULL);
    CHECK(tree_count(root) == 1);
    CHECK(data_eq(sym_tree_search(root, "main"), mk(FUNCT, false, 0)));
    CHECK(sym_tree_search(root, "mai") == NULL);
    CHECK(sym_tree_search(root, "mainx") == NULL);
    sym_tree_dispose(&root);
}

static void test_insert_and_search_many(void)
{
    char *keys[] = {"m", "c", "x", "a", "e", "q", "z", "b", "d", "y"};
    int n = (int)(sizeof keys / sizeof keys[0]);
    tnode *root;
    sym_tree_init(&root);
    for (int i = 0; i < n; i++)
        root = sym_insert(root, keys[i], mk(VAR, false, i));

    CHECK(tree_count(root) == n);
    CHECK(tree_valid(root));
    for (int i = 0; i < n; i++)
        CHECK(data_eq(sym_tree_search(root, keys[i]), mk(VAR, false, i)));
    CHECK(sym_tree_search(root, "f") == NULL);
    CHECK(sym_tree_search(root, "") == NULL);
    sym_tree_dispose(&root);
}

/* sekvencie, ktore v obycajnom BST vytvoria "zoznam" - AVL ich musi vyvazit */
static void insert_sequence_and_check(int n, int mode)
{
    char buf[16];
    tnode *root;
    sym_tree_init(&root);
    for (int i = 0; i < n; i++) {
        int v;
        if (mode == 0) v = i;                                  /* vzostupne */
        else if (mode == 1) v = n - 1 - i;                     /* zostupne  */
        else v = (i % 2) ? n - 1 - i / 2 : i / 2;              /* cik-cak   */
        snprintf(buf, sizeof buf, "k%04d", v);
        root = sym_insert(root, buf, mk(VAR, false, v));
    }
    CHECK(tree_count(root) == n);
    CHECK(tree_is_bst(root, NULL, NULL));
    CHECK(tree_is_avl(root));
    CHECK(tree_heights_consistent(root));
    for (int v = 0; v < n; v++) {
        snprintf(buf, sizeof buf, "k%04d", v);
        CHECK(data_eq(sym_tree_search(root, buf), mk(VAR, false, v)));
    }
    sym_tree_dispose(&root);
}

static void test_avl_ascending(void)  { insert_sequence_and_check(1000, 0); }
static void test_avl_descending(void) { insert_sequence_and_check(1000, 1); }
static void test_avl_zigzag(void)     { insert_sequence_and_check(1000, 2); }

/* vsetky 4 typy rotacii na minimalnych troch uzloch */
static void test_avl_rotations(void)
{
    char *cases[4][3] = {
        {"a", "b", "c"}, /* RR -> lava rotacia   */
        {"c", "b", "a"}, /* LL -> prava rotacia  */
        {"a", "c", "b"}, /* RL -> prava + lava   */
        {"c", "a", "b"}, /* LR -> lava + prava   */
    };
    for (int c = 0; c < 4; c++) {
        tnode *root;
        sym_tree_init(&root);
        for (int i = 0; i < 3; i++)
            root = sym_insert(root, cases[c][i], mk(VAR, false, i));
        CHECK(root != NULL && strcmp(root->key, "b") == 0);
        CHECK(root && root->lPtr && strcmp(root->lPtr->key, "a") == 0);
        CHECK(root && root->rPtr && strcmp(root->rPtr->key, "c") == 0);
        CHECK(tree_valid(root));
        sym_tree_dispose(&root);
    }
}

/*
 * Duplicitny kluc: podla hlavicky vrati pointer na existujuci uzol a vypise
 * "Duplicite value". Navratovu hodnotu preto NEpriradujeme do root.
 * Predpoklad: povodne data sa neprepisu a nevznikne novy uzol.
 */
static void test_duplicate(void)
{
    tnode *root;
    sym_tree_init(&root);
    root = sym_insert(root, "b", mk(VAR, false, 1));
    root = sym_insert(root, "a", mk(VAR, false, 2));
    root = sym_insert(root, "c", mk(VAR, false, 3));

    tnode *r = sym_insert(root, "a", mk(FUNCT, true, 99));
    CHECK(r != NULL);
    /* pri rekurzivnej implementacii je r koren, nie uzol "a" - testujeme
       len to, ze sa strom nezmenil */
    CHECK(tree_count(root) == 3);
    CHECK(data_eq(sym_tree_search(root, "a"), mk(VAR, false, 2)));
    CHECK(tree_valid(root));
    sym_tree_dispose(&root);
}

static void test_min(void)
{
    tnode *root;
    sym_tree_init(&root);
    root = sym_insert(root, "m", mk(VAR, false, 0));
    CHECK(sym_tree_min(root) && strcmp(sym_tree_min(root)->key, "m") == 0);
    root = sym_insert(root, "t", mk(VAR, false, 0));
    CHECK(sym_tree_min(root) && strcmp(sym_tree_min(root)->key, "m") == 0);
    root = sym_insert(root, "d", mk(VAR, false, 0));
    root = sym_insert(root, "B", mk(VAR, false, 0)); /* 'B' < 'd' v ASCII */
    root = sym_insert(root, "_x", mk(VAR, false, 0));
    CHECK(sym_tree_min(root) && strcmp(sym_tree_min(root)->key, "B") == 0);
    sym_tree_dispose(&root);
}

/* sym_tree_search vracia pointer priamo do uzla -> zmena musi pretrvat */
static void test_search_returns_live_pointer(void)
{
    tnode *root;
    sym_tree_init(&root);
    root = sym_insert(root, "f", mk(FUNCT, false, 2));
    tdata *d = sym_tree_search(root, "f");
    CHECK(d != NULL);
    if (d) d->defined = true;
    CHECK(data_eq(sym_tree_search(root, "f"), mk(FUNCT, true, 2)));
    sym_tree_dispose(&root);
}

/*
 * Kontrola navrhu: strom by si mal kluc skopirovat (strdup), lebo lexer
 * buffer sa bude prepisovat. Ak tento test padne a je to zamer, zmaz ho.
 */
static void test_key_is_copied(void)
{
    char buf[8] = "abc";
    tnode *root;
    sym_tree_init(&root);
    root = sym_insert(root, buf, mk(VAR, false, 0));
    strcpy(buf, "zzz");
    CHECK(sym_tree_search(root, "abc") != NULL);
    CHECK(sym_tree_search(root, "zzz") == NULL);
    sym_tree_dispose(&root);
}

static void test_dispose(void)
{
    tnode *root;
    sym_tree_init(&root);
    sym_tree_dispose(&root);         /* prazdny strom - nesmie spadnut */
    CHECK(root == NULL);

    for (int i = 0; i < 50; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "v%d", i);
        root = sym_insert(root, buf, mk(VAR, false, i));
    }
    sym_tree_dispose(&root);
    CHECK(root == NULL);

    /* strom je po dispose znovu pouzitelny */
    root = sym_insert(root, "again", mk(CONSTANT, true, 0));
    CHECK(data_eq(sym_tree_search(root, "again"), mk(CONSTANT, true, 0)));
    sym_tree_dispose(&root);
    CHECK(root == NULL);
}

int main(void)
{
    printf("== Testy stromu ==\n");
    RUN(test_init_empty);
    RUN(test_create_node);
    RUN(test_insert_single);
    RUN(test_insert_and_search_many);
    RUN(test_avl_ascending);
    RUN(test_avl_descending);
    RUN(test_avl_zigzag);
    RUN(test_avl_rotations);
    RUN(test_duplicate);
    RUN(test_min);
    RUN(test_search_returns_live_pointer);
    RUN(test_key_is_copied);
    RUN(test_dispose);
    return SUMMARY();
}
