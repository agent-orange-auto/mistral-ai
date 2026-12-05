#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int test_count;
extern int test_failures;

#define RUN_TEST(fn)                                                        \
    do {                                                                    \
        test_count++;                                                       \
        if (fn() == 0) {                                                    \
            printf("PASS: %s\n", #fn);                                      \
        } else {                                                            \
            printf("FAIL: %s (%s:%d)\n", #fn, __FILE__, __LINE__);          \
            test_failures++;                                                \
        }                                                                   \
    } while (0)

#define TEST_ASSERT(cond)                                                   \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "assert failed: %s (%s:%d)\n",                  \
                    #cond, __FILE__, __LINE__);                             \
            return 1;                                                       \
        }                                                                   \
    } while (0)

#define TEST_ASSERT_STR_EQ(expected, actual)                                \
    do {                                                                    \
        const char *e_ = (expected);                                        \
        const char *a_ = (actual);                                          \
        if (e_ == NULL || a_ == NULL || strcmp(e_, a_) != 0) {              \
            fprintf(stderr, "assert failed: %s == %s (\"%s\" != \"%s\") "   \
                    "(%s:%d)\n", #expected, #actual,                        \
                    e_ ? e_ : "(null)", a_ ? a_ : "(null)",                 \
                    __FILE__, __LINE__);                                    \
            return 1;                                                       \
        }                                                                   \
    } while (0)

#define TEST_REPORT()                                                       \
    do {                                                                    \
        printf("%d test(s), %d failure(s)\n", test_count, test_failures);   \
        return test_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;            \
    } while (0)

#endif
