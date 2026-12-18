/*
 * test_framework.h —— 极简的断言测试框架（不依赖任何第三方库）
 *
 * 用法：每个测试是一个 void test_xxx(void) 函数，里面用断言宏检查结果：
 *   CHECK(条件)                    条件不成立时记一次失败，并打印文件和行号
 *   REQUIRE(条件)                  和 CHECK 一样，但失败时直接结束当前测试
 *   CHECK_INT_EQ(期望值, 实际值)    两个整数不相等时记一次失败
 *   CHECK_STR_EQ(期望值, 实际值)    两个字符串不相等时记一次失败
 * 然后在 test_xxx_run() 里用 RUN_TEST(函数名) 把一组测试跑起来。
 */
#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <string.h>

/* 已经运行的测试函数个数 */
extern int g_tests_run;
/* 没有通过的断言个数 */
extern int g_checks_failed;

/* 记录一次失败的断言。detail 是补充说明，没有就是空字符串 */
void test_report_failure(const char *file, int line, const char *expression, const char *detail);

#define CHECK(condition)                                                     \
    do                                                                       \
    {                                                                        \
        if (!(condition))                                                    \
        {                                                                    \
            test_report_failure(__FILE__, __LINE__, #condition, "");         \
        }                                                                    \
    }                                                                        \
    while (0)

/* 和 CHECK 一样，但条件不成立时直接结束当前测试，免得后面用到无效的数据 */
#define REQUIRE(condition)                                                   \
    do                                                                       \
    {                                                                        \
        if (!(condition))                                                    \
        {                                                                    \
            test_report_failure(__FILE__, __LINE__, #condition, "");         \
            return;                                                          \
        }                                                                    \
    }                                                                        \
    while (0)

#define CHECK_INT_EQ(expected, actual)                                       \
    do                                                                       \
    {                                                                        \
        long long expected_value = (long long)(expected);                    \
        long long actual_value = (long long)(actual);                        \
        if (expected_value != actual_value)                                  \
        {                                                                    \
            char detail[96];                                                 \
            snprintf(detail, sizeof(detail), "期望 %lld，实际 %lld",         \
                     expected_value, actual_value);                          \
            test_report_failure(__FILE__, __LINE__, #actual " == " #expected, detail); \
        }                                                                    \
    }                                                                        \
    while (0)

#define CHECK_STR_EQ(expected, actual)                                       \
    do                                                                       \
    {                                                                        \
        const char *expected_text = (expected);                              \
        const char *actual_text = (actual);                                  \
        if (strcmp(expected_text, actual_text) != 0)                         \
        {                                                                    \
            char detail[256];                                                \
            snprintf(detail, sizeof(detail), "期望 \"%s\"，实际 \"%s\"",     \
                     expected_text, actual_text);                            \
            test_report_failure(__FILE__, __LINE__, #actual " == " #expected, detail); \
        }                                                                    \
    }                                                                        \
    while (0)

#define RUN_TEST(test_func)                                                  \
    do                                                                       \
    {                                                                        \
        printf("[运行] %s\n", #test_func);                                   \
        test_func();                                                         \
        g_tests_run++;                                                       \
    }                                                                        \
    while (0)

#endif /* TEST_FRAMEWORK_H */
