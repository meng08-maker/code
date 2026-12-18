/*
 * test_console.c —— 控制台工具里不依赖键盘输入的那部分测试
 *
 * 读输入的函数（console_read_line 等）需要真实的 stdin，不做自动化测试，
 * 靠实际运行程序来验证。这里只测两个纯粹做计算的格式化函数。
 */
#include "console.h"
#include "test_framework.h"
#include "test_suite.h"

#include <string.h>

static void test_format_duration(void)
{
    char buf[64];

    console_format_duration(0, buf, sizeof(buf));
    CHECK_STR_EQ("0 秒", buf);
    console_format_duration(45, buf, sizeof(buf));
    CHECK_STR_EQ("45 秒", buf);
    console_format_duration(59, buf, sizeof(buf));
    CHECK_STR_EQ("59 秒", buf);
    console_format_duration(60, buf, sizeof(buf));
    CHECK_STR_EQ("1 分 0 秒", buf);
    console_format_duration(125, buf, sizeof(buf));
    CHECK_STR_EQ("2 分 5 秒", buf);
}

static void test_format_time_shape(void)
{
    /* 结果和时区有关，所以只检查格式：YYYY-MM-DD HH:MM:SS */
    static const int separators[] = {4, 7, 10, 13, 16};
    char buf[32];
    int i;
    int s;

    console_format_time((time_t)TEST_BASE_TIME, buf, sizeof(buf));
    CHECK_INT_EQ(19, strlen(buf));
    CHECK(buf[4] == '-');
    CHECK(buf[7] == '-');
    CHECK(buf[10] == ' ');
    CHECK(buf[13] == ':');
    CHECK(buf[16] == ':');

    /* 除了分隔符，其余位置都应该是数字 */
    for (i = 0; i < 19; i++)
    {
        bool is_separator = false;

        for (s = 0; s < (int)(sizeof(separators) / sizeof(separators[0])); s++)
        {
            if (separators[s] == i)
            {
                is_separator = true;
            }
        }
        if (!is_separator)
        {
            CHECK(buf[i] >= '0' && buf[i] <= '9');
        }
    }
}

static void test_tiny_buffers_do_not_overflow(void)
{
    char buf[2];

    /* 缓冲区放不下时给出占位符，而不是写越界 */
    console_format_time((time_t)TEST_BASE_TIME, buf, sizeof(buf));
    CHECK_STR_EQ("-", buf);

    console_format_duration(45, buf, sizeof(buf));
    CHECK(buf[1] == '\0');
}

static void test_display_width_counts_cjk_as_two_columns(void)
{
    /* 这些断言在 GBK 和 UTF-8 下都成立，和编译出来的程序用什么编码无关 */
    CHECK(console_display_width("") == 0);
    CHECK(console_display_width("tom") == 3);
    CHECK(console_display_width("P@ssw0rd!") == 9);   /* 9 个 ASCII 字符就是 9 列 */
    CHECK(console_display_width("普通用户") == 8);
    CHECK(console_display_width("管理员") == 6);
    CHECK(console_display_width("已锁定") == 6);
    CHECK(console_display_width("a中b") == 4);
}

static void test_user_list_values_fit_their_columns(void)
{
    /* 用户列表里“角色”一列固定 10 列宽：最长的“普通用户”也要放得下 */
    CHECK(console_display_width("普通用户") <= 10);
    CHECK(console_display_width("已锁定") <= 10);
}

void test_console_run(void)
{
    RUN_TEST(test_format_duration);
    RUN_TEST(test_format_time_shape);
    RUN_TEST(test_tiny_buffers_do_not_overflow);
    RUN_TEST(test_display_width_counts_cjk_as_two_columns);
    RUN_TEST(test_user_list_values_fit_their_columns);
}
