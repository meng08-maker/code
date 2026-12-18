/*
 * account.h —— 用户账号的数据模型
 *
 * 只描述“一个账号长什么样”，不涉及怎么校验、怎么保存、怎么显示。
 * 以后要给账号加属性（比如昵称、邮箱），在 account_t 里加字段，
 * 再到 account_store.c 的读写函数里补上即可。
 */
#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <stdbool.h>
#include <time.h>

/* 账号最大长度（不含结尾的 '\0'） */
#define ACCOUNT_USERNAME_MAX 20
/* 密码最大长度（不含结尾的 '\0'） */
#define ACCOUNT_PASSWORD_MAX 32

/* 角色：普通用户 / 管理员 */
typedef enum account_role {
    ACCOUNT_ROLE_USER = 0,
    ACCOUNT_ROLE_ADMIN = 1
} account_role_t;

/* 一个用户账号 */
typedef struct account {
    int id;                                  /* 编号，从 1 开始自动递增 */
    char username[ACCOUNT_USERNAME_MAX + 1];  /* 账号 */
    char password[ACCOUNT_PASSWORD_MAX + 1];  /* 密码 */
    account_role_t role;                     /* 角色 */
    int failed_attempts;                     /* 连续登录失败的次数，登录成功后清零 */
    time_t locked_until;                     /* 锁定截止时间，0 表示没有锁定 */
    time_t created_at;                       /* 注册时间 */
} account_t;

/* 判断账号在 now 这个时刻是否处于锁定状态 */
bool account_is_locked(const account_t *account, time_t now);

/* 判断账号是不是管理员 */
bool account_is_admin(const account_t *account);

/*
 * 设置账号名和密码。调用前要先通过 account_validator 的校验，
 * 超出数组长度的部分会被截断，不会写越界。
 */
void account_set_username(account_t *account, const char *username);
void account_set_password(account_t *account, const char *password);

/* 判断输入的密码是否正确 */
bool account_password_matches(const account_t *account, const char *password);

/* 角色的中文名称："普通用户" 或 "管理员"，用于显示 */
const char *account_role_name(account_role_t role);

#endif /* ACCOUNT_H */
