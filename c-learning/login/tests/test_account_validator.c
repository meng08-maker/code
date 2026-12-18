/*
 * test_account_validator.c —— 账号和密码格式校验的测试
 */
#include "account_validator.h"
#include "account_service.h"
#include "test_framework.h"
#include "test_suite.h"

#include <stdio.h>

/* 长度刚好等于下限、上限，以及超出一格的账号和密码 */
#define USERNAME_AT_MIN "abc"                                  /* 3 位 */
#define USERNAME_AT_MAX "abcdefghijklmnopqrst"                /* 20 位 */
#define USERNAME_TOO_LONG "abcdefghijklmnopqrstu"             /* 21 位 */
#define PASSWORD_AT_MIN "abc123"                               /* 6 位 */
#define PASSWORD_AT_MAX "abcdefghijklmnopqrstuvwxyzabcdef"    /* 32 位 */
#define PASSWORD_TOO_LONG "abcdefghijklmnopqrstuvwxyzabcdefg" /* 33 位 */

static void test_username_accepts_valid_values(void)
{
    CHECK(validator_check_username(USERNAME_AT_MIN) == VALIDATOR_OK);
    CHECK(validator_check_username(USERNAME_AT_MAX) == VALIDATOR_OK);
    CHECK(validator_check_username("user_01") == VALIDATOR_OK);
    CHECK(validator_check_username("Tom") == VALIDATOR_OK);
    CHECK(validator_check_username("13800138000") == VALIDATOR_OK);   /* 手机号也可以当账号 */
}

static void test_username_rejects_bad_length(void)
{
    CHECK(validator_check_username("") == VALIDATOR_ERR_USERNAME_LENGTH);
    CHECK(validator_check_username("ab") == VALIDATOR_ERR_USERNAME_LENGTH);
    CHECK(validator_check_username(USERNAME_TOO_LONG) == VALIDATOR_ERR_USERNAME_LENGTH);
}

static void test_username_rejects_bad_chars(void)
{
    CHECK(validator_check_username("ab-cd") == VALIDATOR_ERR_USERNAME_CHAR);
    CHECK(validator_check_username("ab.cd") == VALIDATOR_ERR_USERNAME_CHAR);
    CHECK(validator_check_username("ab cd") == VALIDATOR_ERR_USERNAME_CHAR);
    CHECK(validator_check_username("ab\tcd") == VALIDATOR_ERR_USERNAME_CHAR);
    CHECK(validator_check_username("ab\xcd") == VALIDATOR_ERR_USERNAME_CHAR);   /* 非 ASCII 字节 */
    CHECK(validator_check_username(NULL) == VALIDATOR_ERR_USERNAME_CHAR);
}

static void test_password_accepts_valid_values(void)
{
    CHECK(validator_check_password(PASSWORD_AT_MIN) == VALIDATOR_OK);
    CHECK(validator_check_password(PASSWORD_AT_MAX) == VALIDATOR_OK);
    CHECK(validator_check_password("P@ssw0rd!") == VALIDATOR_OK);
    CHECK(validator_check_password("!@#$%^&*()") == VALIDATOR_OK);
}

static void test_password_rejects_bad_values(void)
{
    CHECK(validator_check_password("") == VALIDATOR_ERR_PASSWORD_LENGTH);
    CHECK(validator_check_password("abc12") == VALIDATOR_ERR_PASSWORD_LENGTH);
    CHECK(validator_check_password(PASSWORD_TOO_LONG) == VALIDATOR_ERR_PASSWORD_LENGTH);
    CHECK(validator_check_password("abc 123") == VALIDATOR_ERR_PASSWORD_CHAR);    /* 空格 */
    CHECK(validator_check_password("abc\t123") == VALIDATOR_ERR_PASSWORD_CHAR);   /* 制表符 */
    CHECK(validator_check_password("abc123\x80") == VALIDATOR_ERR_PASSWORD_CHAR); /* 非 ASCII */
    CHECK(validator_check_password(NULL) == VALIDATOR_ERR_PASSWORD_CHAR);
}

static void test_password_borderline_chars(void)
{
    /* 0x20 空格不行，0x21 感叹号可以；0x7e 波浪号可以，0x7f DEL 不行 */
    CHECK(validator_check_password("abcde\x20") == VALIDATOR_ERR_PASSWORD_CHAR);
    CHECK(validator_check_password("abcde\x21") == VALIDATOR_OK);
    CHECK(validator_check_password("abcde\x7e") == VALIDATOR_OK);
    CHECK(validator_check_password("abcde\x7f") == VALIDATOR_ERR_PASSWORD_CHAR);
}

static void test_every_result_has_a_message(void)
{
    validator_result_t result;

    for (result = VALIDATOR_ERR_USERNAME_LENGTH; result <= VALIDATOR_ERR_PASSWORD_CHAR; result++)
    {
        CHECK(validator_message(result)[0] != '\0');
    }
    CHECK(validator_message(VALIDATOR_OK)[0] == '\0');
}

static void test_message_uses_the_real_limits(void)
{
    char expected[96];

    /* 提示文字里的数字来自宏定义，改了长度限制文字也会跟着变 */
    snprintf(expected, sizeof(expected), "账号长度必须是 %d~%d 位。", ACCOUNT_USERNAME_MIN,
             ACCOUNT_USERNAME_MAX);
    CHECK_STR_EQ(expected, validator_message(VALIDATOR_ERR_USERNAME_LENGTH));
}

static void test_default_admin_passes_validation(void)
{
    /* 默认管理员必须满足规则，否则启动时创建不出来 */
    CHECK(validator_check_username(ACCOUNT_DEFAULT_ADMIN_NAME) == VALIDATOR_OK);
    CHECK(validator_check_password(ACCOUNT_DEFAULT_ADMIN_PASSWORD) == VALIDATOR_OK);
}

void test_account_validator_run(void)
{
    RUN_TEST(test_username_accepts_valid_values);
    RUN_TEST(test_username_rejects_bad_length);
    RUN_TEST(test_username_rejects_bad_chars);
    RUN_TEST(test_password_accepts_valid_values);
    RUN_TEST(test_password_rejects_bad_values);
    RUN_TEST(test_password_borderline_chars);
    RUN_TEST(test_every_result_has_a_message);
    RUN_TEST(test_message_uses_the_real_limits);
    RUN_TEST(test_default_admin_passes_validation);
}
