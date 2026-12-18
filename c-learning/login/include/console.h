/*
 * console.h —— 控制台输入输出工具
 *
 * 把“从键盘读一行”“读一个整数”这类容易出错的细节集中在这里，
 * 界面层（app.c）只管调用，不用再操心缓冲区越界、非法输入、输入结束等问题。
 */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

/* 输入函数的返回状态 */
typedef enum console_status {
    CONSOLE_OK = 0,     /* 读到了内容 */
    CONSOLE_EOF         /* 输入已经结束（读到了文件末尾，例如用户按了 Ctrl+Z） */
} console_status_t;

/* 一行输入（连同结尾的 '\0'）最多允许多少个字符 */
#define CONSOLE_LINE_MAX 256

/*
 * 显示 prompt 后读一行文本，去掉末尾的换行；没有输入内容时 buf 是空字符串。
 * 输入超过缓冲区时会提示，并让用户重新输入。
 */
console_status_t console_read_line(const char *prompt, char *buf, size_t size);

/*
 * 显示 prompt 后读一个 min 到 max 之间的整数。
 * 输入的不是整数、或者超出范围时，会提示并让用户重新输入。
 */
console_status_t console_read_int(const char *prompt, int min, int max, int *value);

/*
 * 显示 prompt 后读取 y 或 n：输入 y 时 answer 为 true，输入 n 时为 false，
 * 其他输入会重新询问。
 */
console_status_t console_read_yes_no(const char *prompt, bool *answer);

/* 显示 message，等用户按回车 */
void console_pause(const char *message);

/* 把时间格式化成 "2026-12-12 01:04:31" 这样的文字 */
void console_format_time(time_t value, char *buf, size_t size);

/* 把秒数格式化成 "45 秒" 或 "2 分 5 秒" 这样的文字 */
void console_format_duration(int seconds, char *buf, size_t size);

/*
 * text 显示在控制台上会占多少列：ASCII 字符占 1 列，汉字占 2 列。
 * 汉字在内存里占几个字节取决于编码（GBK 是 2 个字节，UTF-8 是 3 个），
 * 所以不能用 strlen 的结果来对齐表格，要用这个函数。
 */
int console_display_width(const char *text);

/* 打印 text，再在后面补空格，直到一共占满 width 列（用于让表格的列对齐） */
void console_print_padded(const char *text, int width);

#endif /* CONSOLE_H */
