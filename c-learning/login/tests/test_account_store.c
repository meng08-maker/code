/*
 * test_account_store.c —— 账号存储层的测试
 *
 * 存储层会读写真实的文件，所以这里的测试都使用一个临时数据文件，
 * 每个测试开始前都会先把它删掉。
 */
#include "account_store.h"
#include "test_framework.h"
#include "test_suite.h"

#include <stdio.h>
#include <string.h>

#define BASE_TIME ((time_t)TEST_BASE_TIME)

/* 逐个字段比较两个账号，哪个字段不一样都会单独报告 */
static void check_accounts_are_equal(const account_t *expected, const account_t *actual)
{
    CHECK_INT_EQ(expected->id, actual->id);
    CHECK_STR_EQ(expected->username, actual->username);
    CHECK_STR_EQ(expected->password, actual->password);
    CHECK_INT_EQ(expected->role, actual->role);
    CHECK_INT_EQ(expected->failed_attempts, actual->failed_attempts);
    CHECK_INT_EQ(expected->locked_until, actual->locked_until);
    CHECK_INT_EQ(expected->created_at, actual->created_at);
}

static void test_open_with_missing_file_gives_empty_store(void)
{
    const char *path = test_data_path();
    account_store_t *store = test_open_empty_store();

    REQUIRE(store != NULL);
    CHECK(store_count(store) == 0);
    CHECK(store_get(store, 0) == NULL);
    CHECK(store_find_by_username(store, "tom") == NULL);
    CHECK(store_find_by_id(store, 1) == NULL);
    CHECK_STR_EQ(path, store_path(store));
    /* 还没有做过修改，不应该创建文件 */
    CHECK(!test_file_exists(path));
    store_close(store);
}

static void test_add_assigns_ids_and_creates_file(void)
{
    account_store_t *store = test_open_empty_store();
    account_t tom = test_make_account("tom", "abc123");
    account_t jerry = test_make_account("jerry", "def456");
    int id = 0;

    CHECK(store_add(store, &tom, &id) == STORE_OK);
    CHECK(id == 1);
    CHECK(store_add(store, &jerry, &id) == STORE_OK);
    CHECK(id == 2);
    CHECK(store_count(store) == 2);
    CHECK(test_file_exists(test_data_path()));

    /* 传进去的结构体不会被存储层修改：编号只记在存储里 */
    CHECK(tom.id == 0);

    /* 同名账号不能加两次，也不会多出数据 */
    CHECK(store_add(store, &tom, NULL) == STORE_ERR_DUPLICATE);
    CHECK(store_count(store) == 2);
    store_close(store);
}

static void test_data_survives_reopen(void)
{
    account_store_t *store = test_open_empty_store();
    account_t tom = test_make_account("tom", "abc123");
    account_t jerry = test_make_account("jerry", "P@ssw0rd!");
    const account_t *found;

    /* 第二个账号把每个字段都填上不同的值 */
    tom.id = 1;
    jerry.id = 2;
    jerry.role = ACCOUNT_ROLE_ADMIN;
    jerry.failed_attempts = 3;
    jerry.locked_until = BASE_TIME + 30;
    CHECK(store_add(store, &tom, NULL) == STORE_OK);
    CHECK(store_add(store, &jerry, NULL) == STORE_OK);
    store_close(store);

    /* 重新打开，逐个字段比较 */
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 2);

    found = store_find_by_username(store, "tom");
    REQUIRE(found != NULL);
    check_accounts_are_equal(&tom, found);

    found = store_find_by_id(store, 2);
    REQUIRE(found != NULL);
    check_accounts_are_equal(&jerry, found);

    /* 账号名区分大小写 */
    CHECK(store_find_by_username(store, "Tom") == NULL);
    store_close(store);
}

static void test_longest_values_survive_reopen(void)
{
    const char *long_username = "abcdefghijklmnopqrst";               /* 20 位 */
    const char *long_password = "abcdefghijklmnopqrstuvwxyzabcdef";  /* 32 位 */
    account_store_t *store = test_open_empty_store();
    account_t account = test_make_account(long_username, long_password);
    const account_t *found;

    CHECK(store_add(store, &account, NULL) == STORE_OK);
    store_close(store);

    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    found = store_get(store, 0);
    REQUIRE(found != NULL);
    CHECK_STR_EQ(long_username, found->username);
    CHECK_STR_EQ(long_password, found->password);
    store_close(store);
}

static void test_ids_continue_after_reopen(void)
{
    account_store_t *store = test_open_empty_store();
    account_t a = test_make_account("aaa", "abc123");
    account_t b = test_make_account("bbb", "abc123");
    account_t c = test_make_account("ccc", "abc123");
    account_t d = test_make_account("ddd", "abc123");
    int id = 0;

    CHECK(store_add(store, &a, NULL) == STORE_OK);
    CHECK(store_add(store, &b, NULL) == STORE_OK);
    CHECK(store_add(store, &c, NULL) == STORE_OK);
    CHECK(store_remove(store, 2) == STORE_OK);
    store_close(store);

    /* 重新打开后，新编号从文件里现有的最大编号往后排：3 号还在，所以新账号是 4 号 */
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 2);
    CHECK(store_add(store, &d, &id) == STORE_OK);
    CHECK(id == 4);
    store_close(store);
}

static void test_update_changes_fields_but_not_username(void)
{
    account_store_t *store = test_open_empty_store();
    account_t tom = test_make_account("tom", "abc123");
    account_t modified;
    const account_t *found;
    int id = 0;

    CHECK(store_add(store, &tom, &id) == STORE_OK);

    /* 编号对不上的 update 会被拒绝 */
    modified = tom;
    CHECK(store_update(store, &modified) == STORE_ERR_NOT_FOUND);

    found = store_find_by_id(store, id);
    REQUIRE(found != NULL);
    modified = *found;
    account_set_password(&modified, "newpass1");
    modified.failed_attempts = 2;
    CHECK(store_update(store, &modified) == STORE_OK);

    found = store_find_by_id(store, id);
    REQUIRE(found != NULL);
    CHECK_STR_EQ("newpass1", found->password);
    CHECK(found->failed_attempts == 2);

    /* 就算调用方把账号名改了，update 也不会改动它 */
    modified = *found;
    account_set_username(&modified, "hacker");
    CHECK(store_update(store, &modified) == STORE_OK);
    CHECK(store_find_by_username(store, "hacker") == NULL);
    found = store_find_by_id(store, id);
    REQUIRE(found != NULL);
    CHECK_STR_EQ("tom", found->username);
    store_close(store);
}

static void test_remove_keeps_the_other_accounts(void)
{
    account_store_t *store = test_open_empty_store();
    account_t a = test_make_account("aaa", "abc123");
    account_t b = test_make_account("bbb", "abc123");
    account_t c = test_make_account("ccc", "abc123");
    const account_t *found;

    CHECK(store_add(store, &a, NULL) == STORE_OK);
    CHECK(store_add(store, &b, NULL) == STORE_OK);
    CHECK(store_add(store, &c, NULL) == STORE_OK);

    CHECK(store_remove(store, 2) == STORE_OK);
    CHECK(store_count(store) == 2);
    CHECK(store_find_by_id(store, 2) == NULL);
    found = store_get(store, 0);
    REQUIRE(found != NULL);
    CHECK_STR_EQ("aaa", found->username);
    found = store_get(store, 1);
    REQUIRE(found != NULL);
    CHECK_STR_EQ("ccc", found->username);

    /* 已经删掉的再删一次会报找不到 */
    CHECK(store_remove(store, 2) == STORE_ERR_NOT_FOUND);
    store_close(store);

    /* 删除已经写进文件 */
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 2);
    CHECK(store_find_by_username(store, "bbb") == NULL);
    store_close(store);
}

static void test_removing_everything_leaves_an_empty_store(void)
{
    account_store_t *store = test_open_empty_store();
    account_t tom = test_make_account("tom", "abc123");

    CHECK(store_add(store, &tom, NULL) == STORE_OK);
    CHECK(store_remove(store, 1) == STORE_OK);
    CHECK(store_count(store) == 0);
    CHECK(store_get(store, 0) == NULL);
    store_close(store);

    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 0);
    store_close(store);
}

static void test_many_accounts_trigger_growth(void)
{
    /* 加到比初始容量（16）还多，确认扩容之后数据没有丢 */
    char username[32];
    account_store_t *store = test_open_empty_store();
    int i;

    for (i = 0; i < 40; i++)
    {
        account_t account;

        snprintf(username, sizeof(username), "user_%02d", i);
        account = test_make_account(username, "abc123");
        CHECK(store_add(store, &account, NULL) == STORE_OK);
    }
    CHECK(store_count(store) == 40);

    for (i = 0; i < 40; i++)
    {
        const account_t *found;

        snprintf(username, sizeof(username), "user_%02d", i);
        found = store_find_by_username(store, username);
        REQUIRE(found != NULL);
        CHECK(found->id == i + 1);
    }
    store_close(store);
}

static void test_bad_lines_are_skipped(void)
{
    FILE *file = fopen(test_data_path(), "w");
    account_store_t *store;
    account_t kate = test_make_account("kate", "abc123");
    const account_t *found;
    int id = 0;

    REQUIRE(file != NULL);
    /* 手工写一个混有各种问题的数据文件 */
    fprintf(file, "# this is a comment\n\n");
    fprintf(file, "1\ttom\tabc123\t0\t0\t0\t%ld\n", (long)TEST_BASE_TIME);
    fprintf(file, "garbage\n");                                                         /* 完全不是账号 */
    fprintf(file, "2\tjerry\n");                                                        /* 字段不够 */
    fprintf(file, "3\tbad_role\tabc123\t7\t0\t0\t%ld\n", (long)TEST_BASE_TIME);        /* 角色超出范围 */
    fprintf(file, "1\tdup_id\tabc123\t0\t0\t0\t%ld\n", (long)TEST_BASE_TIME);           /* 编号重复 */
    fprintf(file, "5\ttom\tabc123\t0\t0\t0\t%ld\n", (long)TEST_BASE_TIME);              /* 账号名重复 */
    fprintf(file, "6\tabcdefghijklmnopqrstuvwxy\tabc123\t0\t0\t0\t%ld\n", (long)TEST_BASE_TIME); /* 账号太长 */
    fprintf(file, "7\tjerry\tabc123\t0\t0\t0\t%ld\n", (long)TEST_BASE_TIME);
    fclose(file);

    /* 只有两行是好的，其余都被跳过 */
    store = store_open(test_data_path());
    REQUIRE(store != NULL);
    CHECK(store_count(store) == 2);
    CHECK(store_find_by_username(store, "tom") != NULL);
    found = store_find_by_username(store, "jerry");
    REQUIRE(found != NULL);
    CHECK(found->id == 7);

    /* 下一个编号接着最大的有效编号往后排 */
    CHECK(store_add(store, &kate, &id) == STORE_OK);
    CHECK(id == 8);
    store_close(store);
}

void test_account_store_run(void)
{
    RUN_TEST(test_open_with_missing_file_gives_empty_store);
    RUN_TEST(test_add_assigns_ids_and_creates_file);
    RUN_TEST(test_data_survives_reopen);
    RUN_TEST(test_longest_values_survive_reopen);
    RUN_TEST(test_ids_continue_after_reopen);
    RUN_TEST(test_update_changes_fields_but_not_username);
    RUN_TEST(test_remove_keeps_the_other_accounts);
    RUN_TEST(test_removing_everything_leaves_an_empty_store);
    RUN_TEST(test_many_accounts_trigger_growth);
    RUN_TEST(test_bad_lines_are_skipped);
    remove(test_data_path());
}
