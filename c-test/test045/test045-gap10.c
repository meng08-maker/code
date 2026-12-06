#include <stdio.h>
// 函数声明
int getGCD(int x, int y);

int main(void)
{
    int a, b, c;

    scanf("%d%d", &a, &b);
    // 函数调用
    /* 空1 答案 */
    c = getGCD(a, b);
    printf("%d\n", c);

    return 0;
}

// 函数定义
/* 空2 答案 */
int getGCD(int x, int y)
{
    while (y != 0)
    {
        int r = x % y;
        x = y;
        y = r;
    }
    return x;
}
