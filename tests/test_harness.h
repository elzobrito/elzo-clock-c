#ifndef TEST_HARNESS_H
#define TEST_HARNESS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

extern int g_tests_run;
extern int g_tests_passed;
extern int g_tests_failed;

#define TEST_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        printf("  [FAIL] %s:%d: %s (%s)\n", __FILE__, __LINE__, msg, #cond); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define TEST_ASSERT_STR_EQ(a, b, msg) do { \
    if (strcmp((a), (b)) != 0) { \
        printf("  [FAIL] %s:%d: %s (expected '%s', got '%s')\n", __FILE__, __LINE__, msg, (b), (a)); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define TEST_ASSERT_INT_EQ(a, b, msg) do { \
    if ((a) != (b)) { \
        printf("  [FAIL] %s:%d: %s (expected %d, got %d)\n", __FILE__, __LINE__, msg, (int)(b), (int)(a)); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define RUN_TEST(func) do { \
    printf("Running %s...\n", #func); \
    g_tests_run++; \
    int before_failed = g_tests_failed; \
    func(); \
    if (g_tests_failed == before_failed) { \
        g_tests_passed++; \
        printf("  [PASS] %s\n", #func); \
    } \
} while (0)

#endif /* TEST_HARNESS_H */
