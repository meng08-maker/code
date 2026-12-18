/*
 * main.c —— 程序入口
 *
 * 只做三件事：解析命令行参数、确定数据文件的位置、打开账号存储并启动应用。
 * 具体的交互流程都在 app.c 里。
 *
 * 用法：login.exe [--data 用户数据文件路径]
 * 不指定 --data 时，数据文件放在可执行文件旁边的 data\users.txt。
 */
#include "account_store.h"
#include "app.h"

#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* 数据文件所在的目录名和文件名 */
#define DATA_DIR_NAME "data"
#define DATA_FILE_NAME "users.txt"

static void print_usage(const char *program_name)
{
    fprintf(stderr, "用法：%s [--data 用户数据文件路径]\n", program_name);
}

/* 取得可执行文件所在的目录，带结尾的反斜杠，例如 "D:\code\x64\Debug\" */
static void get_exe_dir(char *buf, size_t size)
{
    DWORD length;
    char *last_backslash;

    length = GetModuleFileNameA(NULL, buf, (DWORD)size);
    if (length == 0 || length >= size)
    {
        /* 取不到路径（或者路径太长放不下）时，就退回用当前目录 */
        snprintf(buf, size, ".\\");
        return;
    }
    last_backslash = strrchr(buf, '\\');
    if (last_backslash != NULL)
    {
        /* 保留反斜杠，方便后面直接拼文件名 */
        last_backslash[1] = '\0';
    }
}

/* 确定默认的数据文件路径：<可执行文件所在目录>\data\users.txt */
static void build_default_data_path(char *buf, size_t size)
{
    char exe_dir[MAX_PATH];

    get_exe_dir(exe_dir, sizeof(exe_dir));

    /* 数据目录不存在就创建一个；目录已经存在时 _mkdir 会返回 -1，可以忽略 */
    snprintf(buf, size, "%s%s", exe_dir, DATA_DIR_NAME);
    _mkdir(buf);

    snprintf(buf, size, "%s%s\\%s", exe_dir, DATA_DIR_NAME, DATA_FILE_NAME);
}

int main(int argc, char *argv[])
{
    char data_path[MAX_PATH];
    const char *requested_path = NULL;
    account_store_t *store;
    int exit_code;
    int i;

    /* 解析命令行参数：目前只支持 --data <路径> */
    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0)
        {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc)
        {
            requested_path = argv[++i];
        }
        else
        {
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (requested_path == NULL)
    {
        build_default_data_path(data_path, sizeof(data_path));
    }
    else if (strlen(requested_path) >= sizeof(data_path))
    {
        fprintf(stderr, "错误：数据文件路径太长了。\n");
        return EXIT_FAILURE;
    }
    else
    {
        snprintf(data_path, sizeof(data_path), "%s", requested_path);
    }

    store = store_open(data_path);
    if (store == NULL)
    {
        fprintf(stderr, "错误：无法读取用户数据文件：%s\n", data_path);
        return EXIT_FAILURE;
    }

    exit_code = app_run(store);

    store_close(store);
    return exit_code;
}
