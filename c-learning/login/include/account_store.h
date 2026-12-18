/*
 * account_store.h —— 账号存储层
 *
 * 负责把账号保存在内存里，并同步到一个文本文件。
 * 上层只能通过这里的函数访问数据，看不到内部是怎么存的。
 *
 * 注意：增、删账号之后，之前用查找函数拿到的指针可能会失效，不要继续使用。
 */
#ifndef ACCOUNT_STORE_H
#define ACCOUNT_STORE_H

#include "account.h"

/* 存储操作的结果 */
typedef enum store_result {
    STORE_OK = 0,         /* 成功 */
    STORE_ERR_NOT_FOUND,  /* 找不到指定的账号 */
    STORE_ERR_DUPLICATE,  /* 账号名已经存在 */
    STORE_ERR_IO,         /* 读写文件失败 */
    STORE_ERR_MEMORY      /* 内存不足 */
} store_result_t;

/* 账号集合。内部结构定义在 account_store.c 里，外部不需要关心 */
typedef struct account_store account_store_t;

/*
 * 打开存储：数据文件存在就读进内存，不存在就从一个空集合开始
 * （文件会在第一次保存时创建）。失败时返回 NULL。
 */
account_store_t *store_open(const char *path);

/* 关闭存储并释放内存 */
void store_close(account_store_t *store);

/* 当前有多少个账号 */
int store_count(const account_store_t *store);

/* 按下标（0 到 count-1）取账号，用于遍历；下标越界返回 NULL */
const account_t *store_get(const account_store_t *store, int index);

/* 按账号名查找，找不到返回 NULL */
const account_t *store_find_by_username(const account_store_t *store, const char *username);

/* 按编号查找，找不到返回 NULL */
const account_t *store_find_by_id(const account_store_t *store, int id);

/*
 * 添加账号并立即保存。编号由存储层分配，通过 out_id 返回（out_id 可以为 NULL）。
 * 调用方只需要填好 username、password、role、created_at。
 */
store_result_t store_add(account_store_t *store, const account_t *account, int *out_id);

/* 用 account 的内容覆盖同编号的账号，并立即保存。编号和账号名不会被改动 */
store_result_t store_update(account_store_t *store, const account_t *account);

/* 删除指定编号的账号，并立即保存 */
store_result_t store_remove(account_store_t *store, int id);

/* 数据文件的路径，就是 store_open 传入的那个 */
const char *store_path(const account_store_t *store);

#endif /* ACCOUNT_STORE_H */
