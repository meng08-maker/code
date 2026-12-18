/*
 * account_validator.h —— 账号和密码的格式校验
 *
 * 只判断“这个字符串本身合不合法”，不查重、不读写文件。
 */
#ifndef ACCOUNT_VALIDATOR_H
#define ACCOUNT_VALIDATOR_H

#include "account.h"

/* 账号最短长度 */
#define ACCOUNT_USERNAME_MIN 3
/* 密码最短长度 */
#define ACCOUNT_PASSWORD_MIN 6

/* 校验结果 */
typedef enum validator_result {
    VALIDATOR_OK = 0,               /* 合法 */
    VALIDATOR_ERR_USERNAME_LENGTH,  /* 账号长度不对 */
    VALIDATOR_ERR_USERNAME_CHAR,    /* 账号里有不允许的字符 */
    VALIDATOR_ERR_PASSWORD_LENGTH,  /* 密码长度不对 */
    VALIDATOR_ERR_PASSWORD_CHAR     /* 密码里有不允许的字符 */
} validator_result_t;

/* 校验账号：3~20 位，只能是字母、数字、下划线（手机号也可以当账号） */
validator_result_t validator_check_username(const char *username);

/* 校验密码：6~32 位，只能是可打印的 ASCII 字符，不能含空格、制表符等空白字符 */
validator_result_t validator_check_password(const char *password);

/*
 * 把校验结果转换成给用户看的中文提示，VALIDATOR_OK 时返回空字符串。
 * 返回的文字存在静态缓冲区里，下一次调用会被覆盖，拿到后要立即使用。
 */
const char *validator_message(validator_result_t result);

#endif /* ACCOUNT_VALIDATOR_H */
