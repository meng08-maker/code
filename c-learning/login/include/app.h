/*
 * app.h —— 应用入口
 *
 * main.c 打开账号存储后调用 app_run()，由它负责全部交互流程。
 */
#ifndef APP_H
#define APP_H

#include "account_store.h"

/*
 * 运行主程序，直到用户选择退出或者输入结束。
 * 返回进程退出码：0 表示正常结束。
 */
int app_run(account_store_t *store);

#endif /* APP_H */
