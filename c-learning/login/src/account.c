/*
 * account.c —— 用户账号数据模型的相关函数
 */
#include "account.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

void account_set_username(account_t *account, const char *username)
{
    assert(account != NULL && username != NULL);
    /* 调用方应该先校验过长度，没校验就是调用方的 bug */
    assert(strlen(username) <= ACCOUNT_USERNAME_MAX);

    snprintf(account->username, sizeof(account->username), "%s", username);
}

void account_set_password(account_t *account, const char *password)
{
    assert(account != NULL && password != NULL);
    assert(strlen(password) <= ACCOUNT_PASSWORD_MAX);

    snprintf(account->password, sizeof(account->password), "%s", password);
}

bool account_is_locked(const account_t *account, time_t now)
{
    assert(account != NULL);

    /* locked_until 存的是锁定的截止时间，没到截止时间就还算锁定 */
    return account->locked_until > now;
}

bool account_is_admin(const account_t *account)
{
    assert(account != NULL);

    return account->role == ACCOUNT_ROLE_ADMIN;
}

bool account_password_matches(const account_t *account, const char *password)
{
    assert(account != NULL && password != NULL);

    /* 密码目前是明文保存的，所以直接比较。
     * 以后要改成加盐哈希，只需要改这里和 account_store.c 的读写。 */
    return strcmp(account->password, password) == 0;
}

const char *account_role_name(account_role_t role)
{
    if (role == ACCOUNT_ROLE_ADMIN)
    {
        return "管理员";
    }
    return "普通用户";
}
