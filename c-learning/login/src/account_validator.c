/*
 * account_validator.c —— 账号和密码的格式校验
 *
 * 规则：
 *   账号：3~20 位，只能是字母、数字、下划线
 *   密码：6~32 位，只能是可打印的 ASCII 字符，不能含空白字符
 */
#include "account_validator.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* 账号里允许出现的一个字符：字母、数字、下划线 */
static bool is_username_char(char c)
{
    bool is_lower = c >= 'a' && c <= 'z';
    bool is_upper = c >= 'A' && c <= 'Z';
    bool is_digit = c >= '0' && c <= '9';

    return is_lower || is_upper || is_digit || c == '_';
}

/* 密码里允许出现的一个字符：0x21 '~' 到 0x7E '~'，正好排除了所有空白字符 */
static bool is_password_char(unsigned char c)
{
    return c >= 0x21 && c <= 0x7E;
}

validator_result_t validator_check_username(const char *username)
{
    size_t length;
    size_t i;

    if (username == NULL)
    {
        return VALIDATOR_ERR_USERNAME_CHAR;
    }
    length = strlen(username);
    if (length < ACCOUNT_USERNAME_MIN || length > ACCOUNT_USERNAME_MAX)
    {
        return VALIDATOR_ERR_USERNAME_LENGTH;
    }
    for (i = 0; i < length; i++)
    {
        if (!is_username_char(username[i]))
        {
            return VALIDATOR_ERR_USERNAME_CHAR;
        }
    }
    return VALIDATOR_OK;
}

validator_result_t validator_check_password(const char *password)
{
    const unsigned char *p;
    size_t length;

    if (password == NULL)
    {
        return VALIDATOR_ERR_PASSWORD_CHAR;
    }
    length = strlen(password);
    if (length < ACCOUNT_PASSWORD_MIN || length > ACCOUNT_PASSWORD_MAX)
    {
        return VALIDATOR_ERR_PASSWORD_LENGTH;
    }
    for (p = (const unsigned char *)password; *p != '\0'; p++)
    {
        if (!is_password_char(*p))
        {
            return VALIDATOR_ERR_PASSWORD_CHAR;
        }
    }
    return VALIDATOR_OK;
}

const char *validator_message(validator_result_t result)
{
    static char message[96];

    switch (result)
    {
    case VALIDATOR_ERR_USERNAME_LENGTH:
        snprintf(message, sizeof(message), "账号长度必须是 %d~%d 位。", ACCOUNT_USERNAME_MIN,
                 ACCOUNT_USERNAME_MAX);
        return message;
    case VALIDATOR_ERR_USERNAME_CHAR:
        return "账号只能包含字母、数字和下划线。";
    case VALIDATOR_ERR_PASSWORD_LENGTH:
        snprintf(message, sizeof(message), "密码长度必须是 %d~%d 位。", ACCOUNT_PASSWORD_MIN,
                 ACCOUNT_PASSWORD_MAX);
        return message;
    case VALIDATOR_ERR_PASSWORD_CHAR:
        return "密码只能包含字母、数字和符号，不能有空格。";
    default:
        return "";
    }
}
