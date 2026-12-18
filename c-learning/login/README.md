# login —— 多用户注册登录系统

用 C17 编写的控制台程序：多用户注册、登录、修改密码、登录失败锁定，以及管理员功能。
使用 Visual Studio 2026 开发，不依赖任何第三方库，数据保存在文本文件里。

## 功能

| 功能 | 说明 |
|---|---|
| 注册 | 账号 3~20 位，只能是字母、数字、下划线，区分大小写；密码 6~32 位可打印 ASCII 字符，不能含空格，要输入两次确认 |
| 登录 | 账号不存在和密码错误的提示相同，不泄露账号有没有注册；已注册的账号会提示剩余尝试次数 |
| 失败锁定 | 同一账号连续失败 5 次锁定 60 秒，到期自动解锁并重新计数 |
| 修改密码 | 登录后可用：验证旧密码，新密码不能和旧密码相同 |
| 管理员 | 一个管理员都没有时自动创建 `admin` / `admin123`；可以查看用户列表、删除用户（不能删除当前登录的账号） |

在任何提示后面直接按回车可以放弃当前操作并返回上一级菜单。

规则里的数字（长度限制、锁定次数和时长、默认管理员等）都是 `include/account_validator.h`
和 `include/account_service.h` 里的常量，可以直接改。

## 目录结构

```
login/
├── login.slnx              解决方案：login（主程序）+ login_tests（单元测试）
├── include/                对外头文件
│   ├── account.h           数据模型 account_t
│   ├── account_validator.h  账号、密码的格式规则
│   ├── account_store.h     存储层接口
│   ├── account_service.h   业务层接口
│   ├── console.h           控制台输入输出工具
│   └── app.h               应用入口
├── src/                    源文件（login 工程）
│   ├── main.c              入口：解析参数、确定数据文件位置、打开存储
│   ├── app.c               界面层：菜单和交互流程
│   ├── console.c           读一行、读整数、对齐输出等
│   ├── account_service.c   业务层：注册、登录、改密、删除
│   ├── account_store.c     存储层：内存动态数组 + 文件读写
│   ├── account_validator.c 格式校验
│   └── account.c           数据模型的小函数
└── tests/                  单元测试（login_tests 工程）
    ├── test_main.c         入口和共用的小工具
    ├── test_framework.h    极简断言框架（CHECK、REQUIRE、RUN_TEST）
    ├── test_suite.h        各测试套件的入口
    └── test_<模块>.c       每个模块一组测试
```

## 打开、编译、运行

1. 双击 `login.slnx` 打开解决方案。
2. 确认 `login` 是启动项目（解决方案资源管理器里名字加粗的那个；不是的话右键 →“设为启动项目”）。
3. 按 F5 调试运行，或 Ctrl+F5 直接运行。

默认生成的是 `x64\Debug\login.exe`。配置（Debug / Release）和平台（x64 / x86）在工具栏上切换。

命令行编译（路径按自己的安装位置调整）：

```
"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" login.slnx -p:Configuration=Debug -p:Platform=x64
```

## 数据文件

- 默认位置是**可执行文件旁边**的 `data\users.txt`（例如 `x64\Debug\data\users.txt`），
  目录不存在时会自动创建。所以无论是 F5 调试还是双击 exe，数据都在同一个地方；
  Debug 和 Release 各有一份数据。
- 用 `--data` 指定其他文件：`login.exe --data D:\tmp\users.txt`。
- 每次增、删、改都会立即整体保存：先写 `users.txt.tmp`，再改名替换，避免写到一半损坏原文件。
- 文件是制表符分隔的文本，一行一个账号，`#` 开头的行是注释：

```
# id  username  password  role(0=user, 1=admin)  failed_attempts  locked_until  created_at
1     admin      admin123  1                       0                0             1797011396
```

  时间是 Unix 时间戳；`locked_until` 为 0 表示没有锁定。

  可以打开查看，也可以手工修改。格式不对、编号重复、账号名重复的行在启动时会被跳过，
  并在屏幕上给出警告，其余正常的数据照常使用。

- 编号在同一次运行中只增不减；重新启动后，新编号从文件里现有的最大编号往后排。

## 运行单元测试

把 `login_tests` 设为启动项目，按 Ctrl+F5 运行。全部通过时会打印“全部通过！”，进程退出码为 0。

命令行方式：

```
msbuild login.slnx -p:Configuration=Debug -p:Platform=x64
x64\Debug\login_tests.exe
```

测试使用系统临时目录下的 `login_test_users.txt`，每个测试开始前都会先删掉它，运行结束后也会清理，
不会碰到真正的数据文件。

新增一个测试：在对应的 `test_<模块>.c` 里写一个 `void test_xxx(void)` 函数，
在该文件末尾的 `test_<模块>_run()` 里用 `RUN_TEST(test_xxx);` 登记即可。
如果要加一个新的测试文件，还要在 VS 里把它添加到 `login_tests` 工程，
并在 `test_suite.h` 里声明入口、在 `test_main.c` 里调用。

## 代码分层

依赖只能向下，不能循环：

| 层 | 文件 | 负责什么 | 可以依赖 |
|---|---|---|---|
| 入口 | `main.c` | 解析参数、确定数据文件位置、打开存储 | `app`、`account_store` |
| 界面层 | `app.c` | 菜单和交互，把业务结果翻译成提示文字 | `console`、`account_service`、`account_store`、`account`、`account_validator` |
| 业务层 | `account_service.c` | 业务规则，只判断并返回结果枚举 | `account_store`、`account_validator`、`account` |
| 存储层 | `account_store.c` | 内存中的账号集合，以及文件的读写 | `account` |
| 工具 | `console.c`、`account_validator.c`、`account.c` | 输入输出、格式校验、模型小函数 | 标准库（校验还依赖 `account`） |

几条约定：

- 业务层不打印任何内容，也不直接读写文件；需要当前时间的函数都把时间当参数（`now`）传进来，
  所以测试可以随意“快进”，不用真的等待锁定过期。
- 界面层不直接碰数据文件，拿到的账号只是存储层给的一份只读视图。
- 存储层的结构体对外不透明，只能通过 `store_` 开头的函数访问。
  增删账号之后，之前拿到的指针可能失效，不要继续使用。

## 如何新增功能

以“给账号加一个昵称字段”和“加一个忘记密码的功能”为例：

1. **加字段**：在 `include/account.h` 的 `account_t` 里加字段，
   再到 `src/account_store.c` 的 `parse_line()` 和 `store_save()` 里补上读写。
2. **加业务规则**：在 `account_service.c` 里写一个 `service_xxx()` 函数，
   在 `account_service.h` 里声明，返回一个能表达各种结果的枚举。
3. **加界面**：在 `app.c` 里写一个 `screen_xxx()` 函数，用 `console_read_*` 读输入、
   调用业务函数、用 `printf` 输出结果，再在对应的菜单里加一个选项。
4. **加测试**：在 `tests/test_account_service.c` 里加用例。
5. **加新文件**：在 VS 里右键工程的“源文件”或“头文件” →“添加 → 新建项”，
   文件才会进入工程。测试要用到的源文件也要添加到 `login_tests` 工程。

如果要保存另一类数据（比如登录日志），照着 `account_store.c/.h` 再写一对 `xxx_store.c/.h`。

## 已知限制

- **密码是明文保存的**，只适合在本机学习。想改成加盐哈希，只需要改
  `account.c` 里的 `account_password_matches()`（以及设置密码的函数）
  和 `account_store.c` 的读写。
- 输入密码时屏幕上会显示明文，没有做 `*` 遮挡。
- 不支持多个进程同时读写同一个数据文件。
- 查找账号是逐个遍历，账号很多（上万）时会慢；到那时可以在存储层加索引，接口不用变。
- 界面层（`app.c`）和读键盘输入的函数没有自动化测试，靠实际运行来验证。

## 其他说明

- 源文件是带 BOM 的 UTF-8 编码，Visual Studio 打开和保存时会自动保留。
  中文提示靠编译器按 BOM 识别编码，所以不需要额外的编译选项。
- 工程用了 `_CRT_SECURE_NO_WARNINGS`，这样可以只用标准 C 的函数
  （`fopen`、`strtol`、`localtime` 等），不绑定 MSVC 专有的 `_s` 系列函数。
