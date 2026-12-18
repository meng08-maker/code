/*
 * account_service.h —— 账号业务层
 *
 * 实现注册、登录、修改密码、删除用户这些业务规则。
 * 这一层只做判断并返回结果：不打印任何内容，也不直接读写文件。
 *
 * 所有需要“当前时间”的函数都把时间当作参数（now）传进来，
 * 这样单元测试可以模拟“过了多久”，不用真的等待。
 */
#ifndef ACCOUNT_SERVICE_H
#define ACCOUNT_SERVICE_H

#include "account.h"
#include "account_store.h"
#include "account_validator.h"

/* 连续登录失败这么多次就锁定账号 */
#define ACCOUNT_MAX_FAILED_ATTEMPTS 5
/* 锁定持续的秒数 */
#define ACCOUNT_LOCK_SECONDS 60

/* 默认管理员的账号和初始密码 */
#define ACCOUNT_DEFAULT_ADMIN_NAME "admin"
#define ACCOUNT_DEFAULT_ADMIN_PASSWORD "admin123"

/* 注册结果 */
typedef enum register_result {
    REGISTER_OK = 0,          /* 注册成功 */
    REGISTER_ERR_VALIDATION,  /* 账号或密码不合法，具体原因见 validation 参数 */
    REGISTER_ERR_TAKEN,       /* 账号名已经被占用 */
    REGISTER_ERR_IO           /* 保存失败 */
} register_result_t;

/* 登录结果 */
typedef enum login_result {
    LOGIN_OK = 0,             /* 登录成功 */
    LOGIN_ERR_CREDENTIALS,    /* 账号不存在或密码错误 */
    LOGIN_ERR_LOCKED,         /* 账号正处于锁定状态 */
    LOGIN_ERR_JUST_LOCKED,    /* 这次失败达到了上限，账号刚被锁定 */
    LOGIN_ERR_IO              /* 保存失败次数时写文件出错 */
} login_result_t;

/* 修改密码结果 */
typedef enum password_result {
    PASSWORD_OK = 0,          /* 修改成功 */
    PASSWORD_ERR_OLD_WRONG,   /* 旧密码不对 */
    PASSWORD_ERR_SAME,        /* 新密码和旧密码相同 */
    PASSWORD_ERR_VALIDATION,  /* 新密码不合法 */
    PASSWORD_ERR_IO           /* 保存失败 */
} password_result_t;

/* 删除用户结果 */
typedef enum delete_result {
    DELETE_OK = 0,            /* 删除成功 */
    DELETE_ERR_NOT_FOUND,     /* 没有这个账号 */
    DELETE_ERR_FORBIDDEN,     /* 操作者不是管理员 */
    DELETE_ERR_SELF,          /* 不能删除当前登录的账号 */
    DELETE_ERR_IO             /* 保存失败 */
} delete_result_t;

/* “确保有管理员”的结果 */
typedef enum admin_bootstrap_result {
    ADMIN_BOOTSTRAP_KEPT = 0,       /* 已经有管理员，什么都不用做 */
    ADMIN_BOOTSTRAP_CREATED,        /* 创建了默认管理员 */
    ADMIN_BOOTSTRAP_ERR_NAME_TAKEN, /* 没有管理员，但 admin 这个名字已被普通用户占用 */
    ADMIN_BOOTSTRAP_ERR_IO          /* 创建失败：写文件出错 */
} admin_bootstrap_result_t;

/*
 * 注册一个新账号，角色固定是普通用户。
 * validation 可以为 NULL；不为 NULL 时，如果返回 REGISTER_ERR_VALIDATION，
 * 会通过它告知是账号还是密码不合法。
 */
register_result_t service_register(account_store_t *store, const char *username,
                                   const char *password, time_t now,
                                   validator_result_t *validation);

/*
 * 登录。只要账号存在，就把账号的最新内容复制到 out_account（可以为 NULL），
 * 失败时界面层可以用它显示“还能尝试几次”“还要锁定多久”。
 */
login_result_t service_login(account_store_t *store, const char *username,
                             const char *password, time_t now, account_t *out_account);

/* 距离被锁定还能再失败几次 */
int service_remaining_attempts(const account_t *account);

/* 还要锁定多少秒；没有锁定返回 0 */
int service_locked_seconds(const account_t *account, time_t now);

/* 修改 user_id 这个账号的密码 */
password_result_t service_change_password(account_store_t *store, int user_id,
                                          const char *old_password, const char *new_password);

/* 删除 username 这个账号。operator_id 是当前登录的账号，只有管理员才能删除 */
delete_result_t service_delete_user(account_store_t *store, int operator_id, const char *username);

/* 确保至少有一个管理员：一个管理员都没有时，创建默认的 admin 账号 */
admin_bootstrap_result_t service_ensure_default_admin(account_store_t *store, time_t now);

#endif /* ACCOUNT_SERVICE_H */
