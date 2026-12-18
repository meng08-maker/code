/*
 * test_account_service.c —— 账号业务层的测试
 *
 * 业务层不依赖键盘和屏幕，但会通过存储层读写文件，
 * 所以这里的测试和存储层一样使用临时数据文件。
 * 时间全部由测试传进去，可以随意“快进”，不需要真的等锁定过期。
 */
#include "account_service.h"
#include "test_framework.h"
#include "test_suite.h"

#include <stdio.h>
#include <string.h>

#define BASE_TIME ((time_t)TEST_BASE_TIME)
#define WRONG_PASSWORD "wrong_password"

/* 用错误的密码连续登录 times 次，每一次都应该返回“账号或密码错误” */
static void fail_login(account_store_t *store, const char *username, int times, time_t now)
{
    int i;

    for (i = 0; i < times; i++)
    {
        CHECK(service_login(store, username, WRONG_PASSWORD, now, NULL) == LOGIN_ERR_CREDENTIALS);
    }
}

static void test_register_adds_a_normal_user(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(store_count(store) == 1);

    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(found->id == 1);
    CHECK_STR_EQ("abc123", found->password);
    CHECK(found->role == ACCOUNT_ROLE_USER);
    CHECK(found->created_at == BASE_TIME);
    CHECK(account_password_matches(found, "abc123"));
    CHECK(!account_password_matches(found, "abc124"));
    store_close(store);
}

static void test_register_rejects_invalid_input(void)
{
    account_store_t *store = test_open_empty_store();
    validator_result_t validation = VALIDATOR_OK;

    CHECK(service_register(store, "ab", "abc123", BASE_TIME, &validation) == REGISTER_ERR_VALIDATION);
    CHECK(validation == VALIDATOR_ERR_USERNAME_LENGTH);
    CHECK(service_register(store, "tom!", "abc123", BASE_TIME, &validation) == REGISTER_ERR_VALIDATION);
    CHECK(validation == VALIDATOR_ERR_USERNAME_CHAR);
    CHECK(service_register(store, "tom", "123", BASE_TIME, &validation) == REGISTER_ERR_VALIDATION);
    CHECK(validation == VALIDATOR_ERR_PASSWORD_LENGTH);
    CHECK(service_register(store, "tom", "abc 123", BASE_TIME, &validation) == REGISTER_ERR_VALIDATION);
    CHECK(validation == VALIDATOR_ERR_PASSWORD_CHAR);

    /* 全部被拒绝，什么都没有存下来 */
    CHECK(store_count(store) == 0);
    store_close(store);
}

static void test_register_rejects_duplicate_username(void)
{
    account_store_t *store = test_open_empty_store();

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(service_register(store, "tom", "other123", BASE_TIME, NULL) == REGISTER_ERR_TAKEN);
    CHECK(store_count(store) == 1);
    /* 原来的密码没有被覆盖 */
    CHECK(account_password_matches(store_find_by_username(store, "tom"), "abc123"));

    /* 账号名区分大小写，Tom 是另一个账号 */
    CHECK(service_register(store, "Tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(store_count(store) == 2);
    store_close(store);
}

static void test_login_succeeds_with_correct_password(void)
{
    account_store_t *store = test_open_empty_store();
    account_t user;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);

    memset(&user, 0, sizeof(user));
    CHECK(service_login(store, "tom", "abc123", BASE_TIME, &user) == LOGIN_OK);
    CHECK(user.id == 1);
    CHECK_STR_EQ("tom", user.username);
    CHECK(user.failed_attempts == 0);

    /* out_account 可以传 NULL，表示不需要账号内容 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME, NULL) == LOGIN_OK);
    store_close(store);
}

static void test_login_fails_for_unknown_user(void)
{
    account_store_t *store = test_open_empty_store();
    account_t user;

    memset(&user, 0, sizeof(user));
    CHECK(service_login(store, "nobody", "abc123", BASE_TIME, &user) == LOGIN_ERR_CREDENTIALS);
    CHECK(user.id == 0);      /* 账号不存在时 out_account 保持原样 */
    CHECK(store_count(store) == 0);
    store_close(store);
}

static void test_login_counts_failures_and_resets_on_success(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;
    account_t user;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);

    /* 失败次数会累加 */
    fail_login(store, "tom", 1, BASE_TIME);
    CHECK(service_login(store, "tom", WRONG_PASSWORD, BASE_TIME, &user) == LOGIN_ERR_CREDENTIALS);
    CHECK(user.failed_attempts == 2);
    CHECK(service_remaining_attempts(&user) == ACCOUNT_MAX_FAILED_ATTEMPTS - 2);

    /* 而且已经保存到了存储里 */
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(found->failed_attempts == 2);

    /* 登录成功后清零 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME, &user) == LOGIN_OK);
    CHECK(user.failed_attempts == 0);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(found->failed_attempts == 0);
    store_close(store);
}

static void test_account_locks_after_too_many_failures(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;
    account_t user;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);

    /* 还差一次就到上限 */
    fail_login(store, "tom", ACCOUNT_MAX_FAILED_ATTEMPTS - 1, BASE_TIME);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(service_remaining_attempts(found) == 1);

    /* 第 5 次失败：账号被锁定 */
    memset(&user, 0, sizeof(user));
    CHECK(service_login(store, "tom", WRONG_PASSWORD, BASE_TIME, &user) == LOGIN_ERR_JUST_LOCKED);
    CHECK(user.locked_until == BASE_TIME + ACCOUNT_LOCK_SECONDS);
    CHECK(user.failed_attempts == 0);       /* 解锁以后重新计数 */
    CHECK(account_is_locked(&user, BASE_TIME));

    /* 锁定期间：密码正确也不行；密码错误也不再计数，也不延长锁定时间 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME + 1, NULL) == LOGIN_ERR_LOCKED);
    CHECK(service_login(store, "tom", WRONG_PASSWORD, BASE_TIME + 1, NULL) == LOGIN_ERR_LOCKED);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(found->locked_until == BASE_TIME + ACCOUNT_LOCK_SECONDS);
    CHECK(found->failed_attempts == 0);

    /* 锁定状态已经写进文件：重新打开也一样 */
    store_close(store);
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK(account_is_locked(found, BASE_TIME + 1));
    store_close(store);
}

static void test_lock_expires_and_counter_restarts(void)
{
    account_store_t *store = test_open_empty_store();
    account_t user;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    fail_login(store, "tom", ACCOUNT_MAX_FAILED_ATTEMPTS - 1, BASE_TIME);
    CHECK(service_login(store, "tom", WRONG_PASSWORD, BASE_TIME, NULL) == LOGIN_ERR_JUST_LOCKED);

    /* 差 1 秒到期：仍然锁定，剩余时间算作 1 秒 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME + ACCOUNT_LOCK_SECONDS - 1, &user) ==
          LOGIN_ERR_LOCKED);
    CHECK(service_locked_seconds(&user, BASE_TIME + ACCOUNT_LOCK_SECONDS - 1) == 1);

    /* 到期的那一刻就可以登录，锁定记录被清除 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME + ACCOUNT_LOCK_SECONDS, &user) == LOGIN_OK);
    CHECK(user.locked_until == 0);
    CHECK(service_locked_seconds(&user, BASE_TIME + ACCOUNT_LOCK_SECONDS) == 0);
    CHECK(service_remaining_attempts(&user) == ACCOUNT_MAX_FAILED_ATTEMPTS);

    /* 解锁后又是满次数：失败 4 次还不会锁定 */
    fail_login(store, "tom", ACCOUNT_MAX_FAILED_ATTEMPTS - 1, BASE_TIME + 100);
    CHECK(service_login(store, "tom", "abc123", BASE_TIME + 101, &user) == LOGIN_OK);
    store_close(store);
}

static void test_locked_seconds_rounds_up(void)
{
    account_t user = test_make_account("tom", "abc123");

    user.locked_until = BASE_TIME + 60;
    CHECK(service_locked_seconds(&user, BASE_TIME) == 60);
    CHECK(service_locked_seconds(&user, BASE_TIME + 59) == 1);
    CHECK(service_locked_seconds(&user, BASE_TIME + 60) == 0);

    user.locked_until = 0;
    CHECK(service_locked_seconds(&user, BASE_TIME) == 0);
    CHECK(service_remaining_attempts(&user) == ACCOUNT_MAX_FAILED_ATTEMPTS);
}

static void test_change_password(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);

    CHECK(service_change_password(store, found->id, "abc123", "newpass1") == PASSWORD_OK);

    /* 旧密码失效，新密码生效 */
    CHECK(service_login(store, "tom", "abc123", BASE_TIME, NULL) == LOGIN_ERR_CREDENTIALS);
    CHECK(service_login(store, "tom", "newpass1", BASE_TIME, NULL) == LOGIN_OK);

    /* 重新打开后依然是新密码 */
    store_close(store);
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK_STR_EQ("newpass1", found->password);
    store_close(store);
}

static void test_change_password_rejections(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;
    int tom_id;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    tom_id = found->id;

    CHECK(service_change_password(store, tom_id, WRONG_PASSWORD, "newpass1") == PASSWORD_ERR_OLD_WRONG);
    CHECK(service_change_password(store, tom_id, "abc123", "123") == PASSWORD_ERR_VALIDATION);
    CHECK(service_change_password(store, tom_id, "abc123", "abc123") == PASSWORD_ERR_SAME);

    /* 三次都被拒绝，密码保持不变 */
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    CHECK_STR_EQ("abc123", found->password);
    store_close(store);
}

static void test_admin_can_delete_another_user(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;
    int admin_id;

    CHECK(service_ensure_default_admin(store, BASE_TIME) == ADMIN_BOOTSTRAP_CREATED);
    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(service_register(store, "jerry", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    found = store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME);
    REQUIRE(found != NULL);
    admin_id = found->id;

    CHECK(service_delete_user(store, admin_id, "tom") == DELETE_OK);
    CHECK(store_find_by_username(store, "tom") == NULL);
    CHECK(store_count(store) == 2);

    /* 删除已经写进文件：重新打开后 tom 不在了，新账号的编号接着 3 号往后排 */
    store_close(store);
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 2);
    CHECK(store_find_by_username(store, "tom") == NULL);
    CHECK(service_register(store, "spike", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    found = store_find_by_username(store, "spike");
    REQUIRE(found != NULL);
    CHECK(found->id == 4);

    /* 不存在的账号删不了；当前登录的账号也不能删 */
    CHECK(service_delete_user(store, admin_id, "tom") == DELETE_ERR_NOT_FOUND);
    CHECK(service_delete_user(store, admin_id, ACCOUNT_DEFAULT_ADMIN_NAME) == DELETE_ERR_SELF);
    CHECK(store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME) != NULL);
    store_close(store);
}

static void test_only_admin_can_delete_users(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;
    int tom_id;

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(service_register(store, "jerry", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    tom_id = found->id;

    /* 普通用户没有权限，数据不受影响 */
    CHECK(service_delete_user(store, tom_id, "jerry") == DELETE_ERR_FORBIDDEN);
    CHECK(store_find_by_username(store, "jerry") != NULL);
    /* 操作者的编号不存在时，同样没有权限 */
    CHECK(service_delete_user(store, 9999, "jerry") == DELETE_ERR_FORBIDDEN);
    store_close(store);
}

static void test_default_admin_is_created_only_once(void)
{
    account_store_t *store = test_open_empty_store();
    const account_t *found;

    CHECK(service_ensure_default_admin(store, BASE_TIME) == ADMIN_BOOTSTRAP_CREATED);
    CHECK(store_count(store) == 1);

    found = store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME);
    REQUIRE(found != NULL);
    CHECK(account_is_admin(found));
    CHECK(account_password_matches(found, ACCOUNT_DEFAULT_ADMIN_PASSWORD));
    CHECK(found->created_at == BASE_TIME);

    /* 已经有管理员了，不会重复创建 */
    CHECK(service_ensure_default_admin(store, BASE_TIME + 1) == ADMIN_BOOTSTRAP_KEPT);
    CHECK(store_count(store) == 1);
    store_close(store);
}

static void test_default_admin_is_created_when_only_users_exist(void)
{
    account_store_t *store = test_open_empty_store();

    CHECK(service_register(store, "tom", "abc123", BASE_TIME, NULL) == REGISTER_OK);
    CHECK(service_ensure_default_admin(store, BASE_TIME) == ADMIN_BOOTSTRAP_CREATED);
    CHECK(store_count(store) == 2);
    CHECK(account_is_admin(store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME)));
    store_close(store);
}

static void test_default_admin_needs_its_name_free(void)
{
    account_store_t *store = test_open_empty_store();
    account_t squatter = test_make_account(ACCOUNT_DEFAULT_ADMIN_NAME, "abc123");

    /* admin 这个名字已经被一个普通用户占着：不能创建，也不能把他变成管理员 */
    CHECK(store_add(store, &squatter, NULL) == STORE_OK);
    CHECK(service_ensure_default_admin(store, BASE_TIME) == ADMIN_BOOTSTRAP_ERR_NAME_TAKEN);
    CHECK(store_count(store) == 1);
    CHECK(!account_is_admin(store_find_by_username(store, ACCOUNT_DEFAULT_ADMIN_NAME)));
    store_close(store);
}

void test_account_service_run(void)
{
    RUN_TEST(test_register_adds_a_normal_user);
    RUN_TEST(test_register_rejects_invalid_input);
    RUN_TEST(test_register_rejects_duplicate_username);
    RUN_TEST(test_login_succeeds_with_correct_password);
    RUN_TEST(test_login_fails_for_unknown_user);
    RUN_TEST(test_login_counts_failures_and_resets_on_success);
    RUN_TEST(test_account_locks_after_too_many_failures);
    RUN_TEST(test_lock_expires_and_counter_restarts);
    RUN_TEST(test_locked_seconds_rounds_up);
    RUN_TEST(test_change_password);
    RUN_TEST(test_change_password_rejections);
    RUN_TEST(test_admin_can_delete_another_user);
    RUN_TEST(test_only_admin_can_delete_users);
    RUN_TEST(test_default_admin_is_created_only_once);
    RUN_TEST(test_default_admin_is_created_when_only_users_exist);
    RUN_TEST(test_default_admin_needs_its_name_free);
    remove(test_data_path());
}
