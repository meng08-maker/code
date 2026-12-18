/*
 * test_main.c —— 单元测试的入口
 *
 * 依次运行各个测试套件，最后汇总结果。
 * 全部通过时返回 0，有任何断言没有通过时返回 1。
 */
#include "test_framework.h"
#include "test_suite.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int g_tests_run = 0;
int g_checks_failed = 0;

void test_report_failure(const char *file, int line, const char *expression, const char *detail)
{
    printf("  [失败] %s:%d  %s", file, line, expression);
    if (detail[0] != '\0')
    {
        printf("  (%s)", detail);
    }
    printf("\n");
    g_checks_failed++;
}

const char *test_data_path(void)
{
    static char path[512];

    if (path[0] == '\0')
    {
        const char *dir = getenv("TEMP");     /* Windows 的临时目录 */

        if (dir == NULL)
        {
            dir = getenv("TMPDIR");           /* Linux / macOS */
        }
        if (dir == NULL)
        {
            dir = ".";
        }
        snprintf(path, sizeof(path), "%s/login_test_users.txt", dir);
    }
    return path;
}

account_store_t *test_open_empty_store(void)
{
    account_store_t *store;

    remove(test_data_path());
    store = store_open(test_data_path());
    /* 连临时文件都打不开，说明测试环境有问题，直接中止 */
    assert(store != NULL);
    return store;
}

account_t test_make_account(const char *username, const char *password)
{
    account_t account;

    memset(&account, 0, sizeof(account));
    account_set_username(&account, username);
    account_set_password(&account, password);
    account.role = ACCOUNT_ROLE_USER;
    account.created_at = (time_t)TEST_BASE_TIME;
    return account;
}

bool test_file_exists(const char *path)
{
    FILE *file = fopen(path, "r");

    if (file == NULL)
    {
        return false;
    }
    fclose(file);
    return true;
}

int main(void)
{
    printf("================ login 单元测试 ================\n");

    test_account_validator_run();
    test_account_service_run();
    test_account_store_run();
    test_console_run();

    printf("\n================ 测试结果 ================\n");
    printf("共运行 %d 个测试，%d 处断言没有通过。\n", g_tests_run, g_checks_failed);
    if (g_checks_failed == 0)
    {
        printf("全部通过！\n");
        return 0;
    }
    printf("有测试失败。\n");
    return 1;
}
