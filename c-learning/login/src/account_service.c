/*
 * account_service.c —— 账号业务层的实现
 */
#include "account_service.h"

#include <assert.h>
#include <string.h>

int service_remaining_attempts(const account_t *account)
{
    assert(account != NULL);

    if (account->failed_attempts >= ACCOUNT_MAX_FAILED_ATTEMPTS)
    {
        return 0;
    }
    return ACCOUNT_MAX_FAILED_ATTEMPTS - account->failed_attempts;
}

int service_locked_seconds(const account_t *account, time_t now)
{
    double seconds;
    int remaining;

    assert(account != NULL);

    if (!account_is_locked(account, now))
    {
        return 0;
    }
    /* 用 difftime 算时间差，再向上取整，避免还锁定着却显示“0 秒” */
    seconds = difftime(account->locked_until, now);
    remaining = (int)seconds;
    if ((double)remaining < seconds)
    {
        remaining++;
    }
    return remaining;
}

/*
 * 记录一次登录失败：失败次数加一，达到上限就锁定账号。
 * account 是存储里那份账号的副本，改完后要写回去。
 */
static login_result_t record_login_failure(account_store_t *store, account_t *account, time_t now)
{
    login_result_t failure;

    account->failed_attempts++;
    if (account->failed_attempts < ACCOUNT_MAX_FAILED_ATTEMPTS)
    {
        failure = LOGIN_ERR_CREDENTIALS;
    }
    else
    {
        /* 达到上限：锁定账号，并把失败次数清零，解锁以后重新计数 */
        account->failed_attempts = 0;
        account->locked_until = now + ACCOUNT_LOCK_SECONDS;
        failure = LOGIN_ERR_JUST_LOCKED;
    }

    return (store_update(store, account) == STORE_OK) ? failure : LOGIN_ERR_IO;
}

register_result_t service_register(account_store_t *store, const char *username,
                                   const char *password, time_t now,
                                   validator_result_t *validation)
{
    account_t account;
    validator_result_t check;

    assert(store != NULL && username != NULL && password != NULL);

    /* 界面层一般已经校验过，这里再查一遍，防止别的调用方漏掉 */
    check = validator_check_username(username);
    if (check == VALIDATOR_OK)
    {
        check = validator_check_password(password);
    }
    if (check != VALIDATOR_OK)
    {
        if (validation != NULL)
        {
            *validation = check;
        }
        return REGISTER_ERR_VALIDATION;
    }
    if (store_find_by_username(store, username) != NULL)
    {
        return REGISTER_ERR_TAKEN;
    }

    memset(&account, 0, sizeof(account));
    account_set_username(&account, username);
    account_set_password(&account, password);
    account.role = ACCOUNT_ROLE_USER;
    account.created_at = now;

    return (store_add(store, &account, NULL) == STORE_OK) ? REGISTER_OK : REGISTER_ERR_IO;
}

login_result_t service_login(account_store_t *store, const char *username, const char *password,
                             time_t now, account_t *out_account)
{
    const account_t *found;
    account_t account;
    login_result_t result;

    assert(store != NULL && username != NULL && password != NULL);

    found = store_find_by_username(store, username);
    if (found == NULL)
    {
        /* 账号不存在：和密码错误返回同样的结果，不透露这个账号有没有注册 */
        return LOGIN_ERR_CREDENTIALS;
    }

    /* 后面可能要修改账号，所以先拷贝一份，改好了再写回存储 */
    account = *found;
    if (account_is_locked(&account, now))
    {
        /* 锁定期间的尝试不计数，也不延长锁定时间 */
        result = LOGIN_ERR_LOCKED;
    }
    else if (!account_password_matches(&account, password))
    {
        result = record_login_failure(store, &account, now);
    }
    else
    {
        /* 登录成功：清零失败次数和锁定时间 */
        account.failed_attempts = 0;
        account.locked_until = 0;
        result = (store_update(store, &account) == STORE_OK) ? LOGIN_OK : LOGIN_ERR_IO;
    }

    /* 把账号的最新内容交给调用方，用来显示“还能尝试几次”“还要锁定多久” */
    if (out_account != NULL)
    {
        *out_account = account;
    }
    return result;
}

password_result_t service_change_password(account_store_t *store, int user_id,
                                          const char *old_password, const char *new_password)
{
    const account_t *found;
    account_t account;

    assert(store != NULL && old_password != NULL && new_password != NULL);

    found = store_find_by_id(store, user_id);
    /* 能走到这里说明这个账号刚刚登录过，找不到就是调用方的 bug */
    assert(found != NULL);

    if (!account_password_matches(found, old_password))
    {
        return PASSWORD_ERR_OLD_WRONG;
    }
    if (validator_check_password(new_password) != VALIDATOR_OK)
    {
        return PASSWORD_ERR_VALIDATION;
    }
    if (account_password_matches(found, new_password))
    {
        return PASSWORD_ERR_SAME;
    }

    account = *found;
    account_set_password(&account, new_password);
    return (store_update(store, &account) == STORE_OK) ? PASSWORD_OK : PASSWORD_ERR_IO;
}

delete_result_t service_delete_user(account_store_t *store, int operator_id, const char *username)
{
    const account_t *operator;
    const account_t *target;

    assert(store != NULL && username != NULL);

    /* 权限检查放在业务层：不管从哪个界面进来，都只有管理员能删 */
    operator = store_find_by_id(store, operator_id);
    if (operator == NULL || !account_is_admin(operator))
    {
        return DELETE_ERR_FORBIDDEN;
    }

    target = store_find_by_username(store, username);
    if (target == NULL)
    {
        return DELETE_ERR_NOT_FOUND;
    }
    if (target->id == operator_id)
    {
        return DELETE_ERR_SELF;
    }
    return (store_remove(store, target->id) == STORE_OK) ? DELETE_OK : DELETE_ERR_IO;
}

admin_bootstrap_result_t service_ensure_default_admin(account_store_t *store, time_t now)
{
    account_t account;
    int i;

    assert(store != NULL);

    for (i = 0; i < store_count(store); i++)
    {
        if (account_is_admin(store_get(store, i)))
        {
            return ADMIN_BOOTSTRAP_KEPT;
        }
    }

    /* 没有管理员，但 admin 这个名字已经被一个普通用户占着
     * （只可能是手动改过数据文件），这时没办法创建默认管理员 */
    if (store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME) != NULL)
    {
        return ADMIN_BOOTSTRAP_ERR_NAME_TAKEN;
    }

    memset(&account, 0, sizeof(account));
    account_set_username(&account, ACCOUNT_DEFAULT_ADMIN_NAME);
    account_set_password(&account, ACCOUNT_DEFAULT_ADMIN_PASSWORD);
    account.role = ACCOUNT_ROLE_ADMIN;
    account.created_at = now;

    return (store_add(store, &account, NULL) == STORE_OK) ? ADMIN_BOOTSTRAP_CREATED
                                                          : ADMIN_BOOTSTRAP_ERR_IO;
}
