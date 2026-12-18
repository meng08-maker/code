/*
 * app.c —— 界面层：菜单和交互流程
 *
 * 这一层只负责“显示什么”和“从用户那里读到什么”：
 * - 所有输入都通过 console.c 读取；
 * - 所有业务判断都交给 account_service.c，这里只把结果翻译成提示文字；
 * - 不直接读写数据文件。
 *
 * 每个画面（screen_ 开头的函数）负责一段完整的交互。
 * 任何时候输入结束（EOF），app->quit 都会被置为 true，各层循环看到后逐层返回。
 * 要加新功能，一般是：在 account_service 里加一个业务函数，再在这里加一个画面和菜单项。
 */
#include "app.h"
#include "account.h"
#include "account_service.h"
#include "account_validator.h"
#include "console.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* 主菜单的选项 */
enum {
    MENU_REGISTER = 1,
    MENU_LOGIN = 2,
    MENU_EXIT = 0
};

/* 用户菜单的选项 */
enum {
    USER_MENU_CHANGE_PASSWORD = 1,
    USER_MENU_LIST_USERS = 2,
    USER_MENU_DELETE_USER = 3,
    USER_MENU_LOGOUT = 0
};

/* 一次输入的三种结局 */
typedef enum input_result {
    INPUT_DONE = 0,     /* 读到了内容 */
    INPUT_CANCELLED,    /* 用户直接回车，放弃这一步 */
    INPUT_ENDED         /* 输入结束，程序要退出了 */
} input_result_t;

/* 应用运行期间的状态 */
typedef struct app {
    account_store_t *store;   /* 账号存储 */
    bool quit;                /* 输入结束时置为 true */
} app_t;

static void screen_main_menu(app_t *app);
static void screen_register(app_t *app);
static void screen_login(app_t *app);
static void screen_user_menu(app_t *app, const account_t *user);
static void screen_change_password(app_t *app, const account_t *user);
static void screen_user_list(const app_t *app);
static void screen_delete_user(app_t *app, const account_t *user);

/*
 * 读一行必须有内容的输入。直接回车返回 INPUT_CANCELLED，输入结束返回 INPUT_ENDED。
 * 下面几个 read_ 开头的函数都遵循这个约定，所以调用处只需要判断是不是 INPUT_DONE。
 */
static input_result_t read_required_line(app_t *app, const char *prompt, char *buf, size_t size)
{
    if (console_read_line(prompt, buf, size) == CONSOLE_EOF)
    {
        app->quit = true;
        return INPUT_ENDED;
    }
    return (buf[0] == '\0') ? INPUT_CANCELLED : INPUT_DONE;
}

/* 读一个合法的账号，不合法时提示并让用户重输 */
static input_result_t read_username(app_t *app, char *buf, size_t size)
{
    input_result_t result;
    validator_result_t check;

    for (;;)
    {
        result = read_required_line(app, "请输入账号（留空回车返回）：", buf, size);
        if (result != INPUT_DONE)
        {
            return result;
        }
        check = validator_check_username(buf);
        if (check == VALIDATOR_OK)
        {
            return INPUT_DONE;
        }
        printf("%s\n", validator_message(check));
    }
}

/* 让用户输入两遍一样的合法密码，结果写进 buf */
static input_result_t read_new_password(app_t *app, const char *prompt, char *buf, size_t size)
{
    char confirm[CONSOLE_LINE_MAX];
    input_result_t result;
    validator_result_t check;

    for (;;)
    {
        result = read_required_line(app, prompt, buf, size);
        if (result != INPUT_DONE)
        {
            return result;
        }
        check = validator_check_password(buf);
        if (check != VALIDATOR_OK)
        {
            printf("%s\n", validator_message(check));
            continue;
        }

        result = read_required_line(app, "请再输入一次密码（留空回车返回）：", confirm,
                                    sizeof(confirm));
        if (result != INPUT_DONE)
        {
            return result;
        }
        if (strcmp(buf, confirm) != 0)
        {
            printf("两次输入的密码不一致，请重新输入。\n");
            continue;
        }
        return INPUT_DONE;
    }
}

static void screen_main_menu(app_t *app)
{
    int choice;

    printf("\n");
    printf("  1. 注册\n");
    printf("  2. 登录\n");
    printf("  0. 退出\n");
    if (console_read_int("请选择：", MENU_EXIT, MENU_LOGIN, &choice) == CONSOLE_EOF)
    {
        app->quit = true;
        return;
    }

    switch (choice)
    {
    case MENU_REGISTER:
        screen_register(app);
        break;
    case MENU_LOGIN:
        screen_login(app);
        break;
    case MENU_EXIT:
        app->quit = true;
        break;
    default:
        break;
    }
}

static void screen_register(app_t *app)
{
    char username[CONSOLE_LINE_MAX];
    char password[CONSOLE_LINE_MAX];
    register_result_t result;

    printf("\n---- 注册 ----\n");

    /* 第 1 步：输入账号 */
    if (read_username(app, username, sizeof(username)) != INPUT_DONE)
    {
        return;
    }

    /* 第 2 步：输入密码并确认 */
    if (read_new_password(app, "请输入密码（留空回车返回）：", password, sizeof(password)) != INPUT_DONE)
    {
        return;
    }

    /* 第 3 步：交给业务层处理，并把结果翻译成提示 */
    result = service_register(app->store, username, password, time(NULL), NULL);
    switch (result)
    {
    case REGISTER_OK:
        printf("注册成功！账号 %s 现在可以登录了。\n", username);
        break;
    case REGISTER_ERR_VALIDATION:
        printf("账号或密码不符合要求。\n");
        break;
    case REGISTER_ERR_TAKEN:
        printf("账号 %s 已经被注册了，请换一个。\n", username);
        break;
    default:
        printf("注册失败：无法保存用户数据。\n");
        break;
    }
    console_pause("按回车键返回主菜单...");
}

static void screen_login(app_t *app)
{
    char username[CONSOLE_LINE_MAX];
    char password[CONSOLE_LINE_MAX];
    char duration[64];
    account_t user;
    login_result_t result;
    time_t now;

    printf("\n---- 登录 ----\n");
    if (read_username(app, username, sizeof(username)) != INPUT_DONE)
    {
        return;
    }
    if (read_required_line(app, "请输入密码（留空回车返回）：", password, sizeof(password)) != INPUT_DONE)
    {
        return;
    }

    now = time(NULL);
    memset(&user, 0, sizeof(user));
    result = service_login(app->store, username, password, now, &user);
    switch (result)
    {
    case LOGIN_OK:
        printf("登录成功，欢迎你，%s！\n", user.username);
        screen_user_menu(app, &user);
        return;
    case LOGIN_ERR_CREDENTIALS:
        /* 账号不存在时（user.id 还是 0）不提示剩余次数，免得泄露账号有没有注册 */
        printf("账号或密码错误");
        if (user.id != 0)
        {
            printf("，还可以尝试 %d 次", service_remaining_attempts(&user));
        }
        printf("。\n");
        break;
    case LOGIN_ERR_JUST_LOCKED:
        console_format_duration(service_locked_seconds(&user, now), duration, sizeof(duration));
        printf("连续 %d 次密码错误，账号已被锁定 %s。\n", ACCOUNT_MAX_FAILED_ATTEMPTS, duration);
        break;
    case LOGIN_ERR_LOCKED:
        console_format_duration(service_locked_seconds(&user, now), duration, sizeof(duration));
        printf("账号正处于锁定状态，请 %s后再试。\n", duration);
        break;
    default:
        printf("登录失败：无法保存用户数据。\n");
        break;
    }
    console_pause("按回车键返回主菜单...");
}

static void screen_user_menu(app_t *app, const account_t *user)
{
    bool is_admin = account_is_admin(user);
    /* 普通用户只能选到 1，管理员才能选到 3，所以下面不用担心权限问题 */
    int max_choice = is_admin ? USER_MENU_DELETE_USER : USER_MENU_CHANGE_PASSWORD;
    int choice;

    while (!app->quit)
    {
        printf("\n---------- 用户菜单 ----------\n");
        printf("当前用户：%s（%s）\n", user->username, account_role_name(user->role));
        printf("  1. 修改密码\n");
        if (is_admin)
        {
            printf("  2. 查看用户列表\n");
            printf("  3. 删除用户\n");
        }
        printf("  0. 退出登录\n");
        if (console_read_int("请选择：", USER_MENU_LOGOUT, max_choice, &choice) == CONSOLE_EOF)
        {
            app->quit = true;
            return;
        }

        switch (choice)
        {
        case USER_MENU_CHANGE_PASSWORD:
            screen_change_password(app, user);
            break;
        case USER_MENU_LIST_USERS:
            screen_user_list(app);
            break;
        case USER_MENU_DELETE_USER:
            screen_delete_user(app, user);
            break;
        case USER_MENU_LOGOUT:
            printf("已退出登录。\n");
            return;
        default:
            break;
        }
    }
}

static void screen_change_password(app_t *app, const account_t *user)
{
    char old_password[CONSOLE_LINE_MAX];
    char new_password[CONSOLE_LINE_MAX];
    password_result_t result;

    printf("\n---- 修改密码 ----\n");
    if (read_required_line(app, "请输入旧密码（留空回车返回）：", old_password,
                           sizeof(old_password)) != INPUT_DONE)
    {
        return;
    }
    if (read_new_password(app, "请输入新密码（留空回车返回）：", new_password,
                          sizeof(new_password)) != INPUT_DONE)
    {
        return;
    }

    result = service_change_password(app->store, user->id, old_password, new_password);
    switch (result)
    {
    case PASSWORD_OK:
        printf("密码修改成功，下次登录请使用新密码。\n");
        break;
    case PASSWORD_ERR_OLD_WRONG:
        printf("旧密码不正确。\n");
        break;
    case PASSWORD_ERR_SAME:
        printf("新密码不能和旧密码相同。\n");
        break;
    case PASSWORD_ERR_VALIDATION:
        printf("新密码不符合要求。\n");
        break;
    default:
        printf("修改失败：无法保存用户数据。\n");
        break;
    }
    console_pause("按回车键返回...");
}

static void screen_user_list(const app_t *app)
{
    char created[32];
    char id_text[16];
    time_t now;
    int count;
    int i;

    now = time(NULL);
    count = store_count(app->store);

    printf("\n---- 用户列表（共 %d 个）----\n", count);
    /* 汉字和字母在屏幕上占的宽度不一样，要按显示宽度补空格才能对齐 */
    console_print_padded("编号", 6);
    console_print_padded("账号", 22);
    console_print_padded("角色", 10);
    console_print_padded("状态", 10);
    printf("%s\n", "注册时间");
    for (i = 0; i < count; i++)
    {
        const account_t *account = store_get(app->store, i);

        console_format_time(account->created_at, created, sizeof(created));
        snprintf(id_text, sizeof(id_text), "%d", account->id);
        console_print_padded(id_text, 6);
        console_print_padded(account->username, 22);
        console_print_padded(account_role_name(account->role), 10);
        console_print_padded(account_is_locked(account, now) ? "已锁定" : "正常", 10);
        printf("%s\n", created);
    }
    console_pause("按回车键返回...");
}

static void screen_delete_user(app_t *app, const account_t *user)
{
    char username[CONSOLE_LINE_MAX];
    const account_t *target;
    bool confirmed = false;
    delete_result_t result;

    printf("\n---- 删除用户 ----\n");
    if (read_required_line(app, "请输入要删除的账号（留空回车返回）：", username,
                           sizeof(username)) != INPUT_DONE)
    {
        return;
    }

    target = store_find_by_username(app->store, username);
    if (target == NULL)
    {
        printf("没有找到账号 %s。\n", username);
        console_pause("按回车键返回...");
        return;
    }
    printf("即将删除：%s（%s）\n", target->username, account_role_name(target->role));
    if (console_read_yes_no("确定要删除吗？(y/n)：", &confirmed) == CONSOLE_EOF)
    {
        app->quit = true;
        return;
    }
    if (!confirmed)
    {
        printf("已取消删除。\n");
        return;
    }

    /* 删除之后 target 指向的内容就失效了，所以只用账号名这个副本 */
    result = service_delete_user(app->store, user->id, username);
    switch (result)
    {
    case DELETE_OK:
        printf("已删除用户 %s。\n", username);
        break;
    case DELETE_ERR_NOT_FOUND:
        printf("没有找到账号 %s。\n", username);
        break;
    case DELETE_ERR_FORBIDDEN:
        printf("只有管理员才能删除用户。\n");
        break;
    case DELETE_ERR_SELF:
        printf("不能删除当前登录的账号。\n");
        break;
    default:
        printf("删除失败：无法保存用户数据。\n");
        break;
    }
    console_pause("按回车键返回...");
}

int app_run(account_store_t *store)
{
    app_t app;
    admin_bootstrap_result_t bootstrap;

    assert(store != NULL);

    app.store = store;
    app.quit = false;

    printf("========== 用户登录系统 ==========\n");
    printf("用户数据文件：%s\n", store_path(store));

    /* 第一次运行时没有任何账号，先准备一个管理员 */
    bootstrap = service_ensure_default_admin(store, time(NULL));
    if (bootstrap == ADMIN_BOOTSTRAP_CREATED)
    {
        printf("还没有管理员账号，已创建默认管理员：%s，初始密码：%s\n",
               ACCOUNT_DEFAULT_ADMIN_NAME, ACCOUNT_DEFAULT_ADMIN_PASSWORD);
        printf("（这个密码只适合在本机练习，请登录后尽快修改。）\n");
    }
    else if (bootstrap == ADMIN_BOOTSTRAP_ERR_NAME_TAKEN)
    {
        printf("警告：没有管理员账号，而 %s 这个名字已经被普通用户占用，无法创建默认管理员。\n",
               ACCOUNT_DEFAULT_ADMIN_NAME);
    }
    else if (bootstrap == ADMIN_BOOTSTRAP_ERR_IO)
    {
        fprintf(stderr, "错误：无法写入用户数据文件：%s\n", store_path(store));
        return 1;
    }

    while (!app.quit)
    {
        screen_main_menu(&app);
    }

    printf("感谢使用，再见！\n");
    return 0;
}
