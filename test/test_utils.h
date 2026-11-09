/*
 * test_utils.h - minimalisticky testovaci framework.
 * Neincluduje ziadnu hlavicku tabulky, takze sa da pouzit v kazdom teste.
 */
#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdio.h>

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
    (printf("\n%d kontrol, %d zlyhalo\n\n", checks_run, checks_failed),    \
     checks_failed ? 1 : 0)

#endif
