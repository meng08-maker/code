#include <stdio.h>
#include <math.h>
// 函数声明
int cal(int x, char op, int y);

int main(void)
{
    int a, b, c;
    char ch;

    scanf("%d%c%d", &a, &ch, &b);
    // 函数调用
    /* 空1 答案 */
    c = cal(a, ch, b);
    printf("%d\n", c);

    return 0;
}

// 函数定义
/* 空2 答案 */
int cal(int x, char op, int y)
{
    if (op == '+')
        return x + y;
    else if (op == '-')
        return x - y;
    else if (op == '*')
        return x * y;
    else if (op == '/')
        return x / y;
    return 0;
}
