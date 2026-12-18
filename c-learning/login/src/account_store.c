/*
 * account_store.c —— 账号存储层的实现
 *
 * 内存里用一个动态数组保存全部账号（不够用时自动扩容），
 * 并同步保存到一个文本文件。一行一个账号，用制表符分隔：
 *
 *   编号  账号  密码  角色  连续失败次数  锁定截止时间  注册时间
 *
 * 以 # 开头的行是注释，读取时会跳过；格式不对的行也会跳过并给出警告。
 * 保存时先写临时文件再改名，避免写到一半把原文件弄坏。
 */
#include "account_store.h"

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 数组第一次分配的容量，之后每次扩容都翻倍 */
#define STORE_INITIAL_CAPACITY 16
/* 读取数据文件时，一行最多允许多少个字符 */
#define STORE_LINE_MAX 512

struct account_store {
    char *path;          /* 数据文件路径 */
    account_t *items;    /* 动态数组：capacity 是容量，count 是实际个数 */
    int count;
    int capacity;
    int next_id;         /* 下一个新账号的编号 */
};

/* 复制一个字符串到新分配的内存里，失败返回 NULL */
static char *duplicate_string(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = (char *)malloc(length);

    if (copy != NULL)
    {
        memcpy(copy, text, length);
    }
    return copy;
}

/* 确保数组还能再放至少一个账号，必要时扩容 */
static bool reserve_capacity(account_store_t *store)
{
    int capacity;
    account_t *items;

    if (store->count < store->capacity)
    {
        return true;
    }
    capacity = (store->capacity > 0) ? store->capacity * 2 : STORE_INITIAL_CAPACITY;
    items = (account_t *)realloc(store->items, (size_t)capacity * sizeof(account_t));
    if (items == NULL)
    {
        return false;
    }
    store->items = items;
    store->capacity = capacity;
    return true;
}

/* 返回账号名对应的下标，找不到返回 -1 */
static int find_index_by_username(const account_store_t *store, const char *username)
{
    int i;

    for (i = 0; i < store->count; i++)
    {
        if (strcmp(store->items[i].username, username) == 0)
        {
            return i;
        }
    }
    return -1;
}

/* 返回编号对应的下标，找不到返回 -1 */
static int find_index_by_id(const account_store_t *store, int id)
{
    int i;

    for (i = 0; i < store->count; i++)
    {
        if (store->items[i].id == id)
        {
            return i;
        }
    }
    return -1;
}

/* 把一个账号放到数组末尾。不负责保存文件，也不检查账号是否重复 */
static bool append_item(account_store_t *store, const account_t *account)
{
    if (!reserve_capacity(store))
    {
        return false;
    }
    store->items[store->count] = *account;
    store->count++;
    return true;
}

/* 判断一行是不是空行或注释行 */
static bool is_skippable_line(const char *line)
{
    const unsigned char *p;

    for (p = (const unsigned char *)line; *p != '\0'; p++)
    {
        if (*p == '#')
        {
            return true;
        }
        if (!isspace(*p))
        {
            return false;
        }
    }
    return true;
}

/*
 * 解析一行数据，成功返回 true 并把内容写进 account。
 * 各字段用空白分隔（文件里是制表符）。长度、取值不合理的数据视为损坏。
 */
static bool parse_line(const char *line, account_t *account)
{
    char username[128];
    char password[128];
    int role;
    long long locked_until;
    long long created_at;

    memset(account, 0, sizeof(*account));
    if (sscanf(line, "%d %127s %127s %d %d %lld %lld", &account->id, username, password, &role,
               &account->failed_attempts, &locked_until, &created_at) != 7)
    {
        return false;
    }
    if (account->id <= 0 || role < ACCOUNT_ROLE_USER || role > ACCOUNT_ROLE_ADMIN ||
        account->failed_attempts < 0 || locked_until < 0 || created_at < 0)
    {
        return false;
    }
    if (strlen(username) > ACCOUNT_USERNAME_MAX || strlen(password) > ACCOUNT_PASSWORD_MAX)
    {
        return false;
    }

    account->role = (account_role_t)role;
    account_set_username(account, username);
    account_set_password(account, password);
    account->locked_until = (time_t)locked_until;
    account->created_at = (time_t)created_at;
    return true;
}

/* 把数据文件里的账号读进内存。文件不存在不算错误（第一次运行时就没有文件） */
static bool store_load(account_store_t *store)
{
    FILE *file;
    char line[STORE_LINE_MAX];
    int line_number = 0;

    file = fopen(store->path, "r");
    if (file == NULL)
    {
        return errno == ENOENT;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        account_t account;
        bool is_bad = false;

        memset(&account, 0, sizeof(account));
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(file))
        {
            /* 这一行比缓冲区还长：把剩下的部分读完，整行当作坏行 */
            int c;

            while ((c = fgetc(file)) != EOF && c != '\n')
            {
            }
            is_bad = true;
        }
        else if (!is_skippable_line(line))
        {
            if (!parse_line(line, &account) || find_index_by_id(store, account.id) >= 0 ||
                find_index_by_username(store, account.username) >= 0)
            {
                is_bad = true;
            }
            else if (!append_item(store, &account))
            {
                fclose(file);
                return false;
            }
            else if (account.id >= store->next_id)
            {
                /* 新编号从文件里最大的编号往后排，保证不和已有的账号重复 */
                store->next_id = account.id + 1;
            }
        }

        if (is_bad)
        {
            fprintf(stderr, "警告：%s 第 %d 行格式不对，已跳过。\n", store->path, line_number);
        }
    }

    /* 读到一半出错时不能当作成功，否则下次保存会把剩下的数据覆盖掉 */
    if (ferror(file))
    {
        fclose(file);
        return false;
    }
    fclose(file);
    return true;
}

/* 把内存里的全部账号写入数据文件 */
static bool store_save(account_store_t *store)
{
    char *temp_path;
    FILE *file;
    size_t path_length;
    bool ok = true;
    int i;

    /* 临时文件和数据文件放在同一个目录，最后改名时才不会跨盘 */
    path_length = strlen(store->path);
    temp_path = (char *)malloc(path_length + 5);
    if (temp_path == NULL)
    {
        return false;
    }
    snprintf(temp_path, path_length + 5, "%s.tmp", store->path);

    file = fopen(temp_path, "w");
    if (file == NULL)
    {
        free(temp_path);
        return false;
    }

    /* 文件头用纯 ASCII，保证数据文件用任何编辑器打开都不会乱码 */
    fprintf(file, "# login user data file - one account per line, tab separated.\n");
    fprintf(file, "# id  username  password  role(0=user, 1=admin)  failed_attempts  locked_until  created_at\n");
    for (i = 0; i < store->count && ok; i++)
    {
        const account_t *account = &store->items[i];

        ok = fprintf(file, "%d\t%s\t%s\t%d\t%d\t%lld\t%lld\n", account->id, account->username,
                     account->password, (int)account->role, account->failed_attempts,
                     (long long)account->locked_until, (long long)account->created_at) > 0;
    }
    /* fclose 负责把缓冲区里的内容写进磁盘，它的返回值也要检查（比如磁盘满了） */
    if (fclose(file) != 0)
    {
        ok = false;
    }

    if (ok && rename(temp_path, store->path) != 0)
    {
        /* 个别平台不允许 rename 覆盖已有的文件：先删掉旧文件再改名 */
        remove(store->path);
        ok = rename(temp_path, store->path) == 0;
    }
    if (!ok)
    {
        remove(temp_path);
    }
    free(temp_path);
    return ok;
}

account_store_t *store_open(const char *path)
{
    account_store_t *store;

    assert(path != NULL);

    store = (account_store_t *)calloc(1, sizeof(account_store_t));
    if (store == NULL)
    {
        return NULL;
    }
    store->next_id = 1;   /* 编号从 1 开始 */
    store->path = duplicate_string(path);
    if (store->path == NULL || !store_load(store))
    {
        store_close(store);
        return NULL;
    }
    return store;
}

void store_close(account_store_t *store)
{
    if (store == NULL)
    {
        return;
    }
    free(store->path);
    free(store->items);
    free(store);
}

int store_count(const account_store_t *store)
{
    assert(store != NULL);

    return store->count;
}

const account_t *store_get(const account_store_t *store, int index)
{
    assert(store != NULL);

    if (index < 0 || index >= store->count)
    {
        return NULL;
    }
    return &store->items[index];
}

const account_t *store_find_by_username(const account_store_t *store, const char *username)
{
    int index;

    assert(store != NULL && username != NULL);

    index = find_index_by_username(store, username);
    return (index >= 0) ? &store->items[index] : NULL;
}

const account_t *store_find_by_id(const account_store_t *store, int id)
{
    int index;

    assert(store != NULL);

    index = find_index_by_id(store, id);
    return (index >= 0) ? &store->items[index] : NULL;
}

store_result_t store_add(account_store_t *store, const account_t *account, int *out_id)
{
    int added_id;

    assert(store != NULL && account != NULL);

    if (find_index_by_username(store, account->username) >= 0)
    {
        return STORE_ERR_DUPLICATE;
    }
    if (!reserve_capacity(store))
    {
        return STORE_ERR_MEMORY;
    }

    added_id = store->next_id;
    store->items[store->count] = *account;
    store->items[store->count].id = added_id;
    store->count++;
    store->next_id++;

    if (!store_save(store))
    {
        /* 保存失败就撤回刚才的修改，保证内存和文件一致 */
        store->count--;
        store->next_id--;
        return STORE_ERR_IO;
    }
    if (out_id != NULL)
    {
        *out_id = added_id;
    }
    return STORE_OK;
}

store_result_t store_update(account_store_t *store, const account_t *account)
{
    int index;
    account_t previous;

    assert(store != NULL && account != NULL);

    index = find_index_by_id(store, account->id);
    if (index < 0)
    {
        return STORE_ERR_NOT_FOUND;
    }

    previous = store->items[index];
    store->items[index] = *account;
    /* 编号和账号名是账号的“身份”，不允许通过 update 改掉 */
    store->items[index].id = previous.id;
    account_set_username(&store->items[index], previous.username);

    if (!store_save(store))
    {
        store->items[index] = previous;
        return STORE_ERR_IO;
    }
    return STORE_OK;
}

store_result_t store_remove(account_store_t *store, int id)
{
    int index;
    account_t removed;

    assert(store != NULL);

    index = find_index_by_id(store, id);
    if (index < 0)
    {
        return STORE_ERR_NOT_FOUND;
    }

    removed = store->items[index];
    /* 后面的账号整体往前挪一位，把要删的那个盖掉 */
    memmove(&store->items[index], &store->items[index + 1],
            (size_t)(store->count - index - 1) * sizeof(account_t));
    store->count--;

    if (!store_save(store))
    {
        /* 保存失败就把它放回原位 */
        memmove(&store->items[index + 1], &store->items[index],
                (size_t)(store->count - index) * sizeof(account_t));
        store->items[index] = removed;
        store->count++;
        return STORE_ERR_IO;
    }
    return STORE_OK;
}

const char *store_path(const account_store_t *store)
{
    assert(store != NULL);

    return store->path;
}
