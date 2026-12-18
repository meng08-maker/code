/*
 * console.c —— 控制台输入输出工具的实现
 *
 * 所有输入都是先用 fgets 读一整行，再对这一行做处理。
 * 这样不会出现 scanf 把换行符留在输入缓冲区、导致下一次读取出错的问题。
 */
#include "console.h"

#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* 读掉当前这一行剩下的部分（直到换行或输入结束） */
static void discard_rest_of_line(void)
{
    int c;

    do
    {
        c = fgetc(stdin);
    } while (c != '\n' && c != EOF);
}

console_status_t console_read_line(const char *prompt, char *buf, size_t size)
{
    assert(prompt != NULL && buf != NULL && size > 1);

    for (;;)
    {
        size_t length;

        /* 提示后面不换行，光标停在后面等输入 */
        fputs(prompt, stdout);
        fflush(stdout);

        if (fgets(buf, (int)size, stdin) == NULL)
        {
            /* 输入结束了，换一行再退出，免得后面的提示接在后面 */
            printf("\n");
            buf[0] = '\0';
            return CONSOLE_EOF;
        }

        length = strlen(buf);
        if (length + 1 == size && buf[length - 1] != '\n')
        {
            /* 缓冲区读满了还没见到换行：这一行太长，丢掉剩下的部分并重输 */
            discard_rest_of_line();
            printf("输入太长了，最多只能输入 %d 个字符，请重新输入。\n", (int)size - 1);
            continue;
        }

        /* 去掉行尾的换行 */
        while (length > 0 && (buf[length - 1] == '\n' || buf[length - 1] == '\r'))
        {
            buf[length - 1] = '\0';
            length--;
        }
        return CONSOLE_OK;
    }
}

console_status_t console_read_int(const char *prompt, int min, int max, int *value)
{
    char line[CONSOLE_LINE_MAX];
    console_status_t status;
    char *end;
    long number;

    assert(prompt != NULL && value != NULL && min <= max);

    for (;;)
    {
        status = console_read_line(prompt, line, sizeof(line));
        if (status != CONSOLE_OK)
        {
            return status;
        }

        /* strtol 会跳过开头的空白，end 停在第一个不是数字的位置 */
        number = strtol(line, &end, 10);
        while (isspace((unsigned char)*end))
        {
            end++;
        }
        if (end != line && *end == '\0' && number >= min && number <= max)
        {
            *value = (int)number;
            return CONSOLE_OK;
        }
        printf("请输入 %d 到 %d 之间的整数。\n", min, max);
    }
}

console_status_t console_read_yes_no(const char *prompt, bool *answer)
{
    char line[CONSOLE_LINE_MAX];
    console_status_t status;

    assert(prompt != NULL && answer != NULL);

    for (;;)
    {
        status = console_read_line(prompt, line, sizeof(line));
        if (status != CONSOLE_OK)
        {
            return status;
        }
        if (strcmp(line, "y") == 0 || strcmp(line, "Y") == 0)
        {
            *answer = true;
            return CONSOLE_OK;
        }
        if (strcmp(line, "n") == 0 || strcmp(line, "N") == 0)
        {
            *answer = false;
            return CONSOLE_OK;
        }
        printf("请输入 y 或 n。\n");
    }
}

void console_pause(const char *message)
{
    char line[CONSOLE_LINE_MAX];

    assert(message != NULL);

    /* 读到的内容直接丢掉；如果输入已经结束，就不做任何事 */
    (void)console_read_line(message, line, sizeof(line));
}

/* 汉字在内存里占几个字节：GBK 里是 2 个，UTF-8 里是 3 个，所以先量一下“中”字 */
static int bytes_per_cjk_char(void)
{
    static int length = 0;

    if (length == 0)
    {
        length = (int)strlen("中");
    }
    return length;
}

int console_display_width(const char *text)
{
    int ascii_bytes = 0;
    int cjk_bytes = 0;
    const unsigned char *p;

    assert(text != NULL);

    for (p = (const unsigned char *)text; *p != '\0'; p++)
    {
        if (*p < 0x80)
        {
            ascii_bytes++;
        }
        else
        {
            cjk_bytes++;
        }
    }
    return ascii_bytes + (cjk_bytes / bytes_per_cjk_char()) * 2;
}

void console_print_padded(const char *text, int width)
{
    int i;

    assert(text != NULL);

    fputs(text, stdout);
    for (i = console_display_width(text); i < width; i++)
    {
        putchar(' ');
    }
}

void console_format_time(time_t value, char *buf, size_t size)
{
    struct tm *local;

    assert(buf != NULL && size > 0);

    local = localtime(&value);
    if (local == NULL || strftime(buf, size, "%Y-%m-%d %H:%M:%S", local) == 0)
    {
        /* 这个时间没法表示，或者缓冲区太小 */
        snprintf(buf, size, "-");
    }
}

void console_format_duration(int seconds, char *buf, size_t size)
{
    assert(buf != NULL && size > 0);

    if (seconds < 60)
    {
        snprintf(buf, size, "%d 秒", seconds);
    }
    else
    {
        snprintf(buf, size, "%d 分 %d 秒", seconds / 60, seconds % 60);
    }
}
