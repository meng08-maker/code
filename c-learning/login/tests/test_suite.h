/*
 * test_suite.h —— 各个测试套件的入口和共用的小工具
 *
 * 每个套件的实现在对应的 test_<模块>.c 里，由 test_main.c 统一调用。
 */
#ifndef TEST_SUITE_H
#define TEST_SUITE_H

#include "account_store.h"

#include <stdbool.h>

/* 测试里统一使用的“当前时间”（Unix 时间戳），避免测试依赖真实的时钟 */
#define TEST_BASE_TIME 1700000000L

void test_account_validator_run(void);
void test_account_service_run(void);
void test_account_store_run(void);
void test_console_run(void);

/* ---- 下面是共用的小工具，定义在 test_main.c 里 ---- */

/* 测试用的临时数据文件路径（在系统临时目录下） */
const char *test_data_path(void);

/* 删掉临时数据文件，然后打开一个空的存储。每个测试都从它开始 */
account_store_t *test_open_empty_store(void);

/* 造一个准备添加到存储里的普通用户账号，注册时间是 TEST_BASE_TIME */
account_t test_make_account(const char *username, const char *password);

/* 文件是否存在 */
bool test_file_exists(const char *path);

#endif /* TEST_SUITE_H */
