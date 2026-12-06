#include <stdio.h>
// 函数声明
int factorial(int n);

int main(void)
{
    int m, f, i;

    scanf("%d", &m);
    // 函数调用
    /* 空1 答案 */
    f = 0;
    for (i = 1; i <= m; i++)
        f += factorial(i);
    printf("%d\n", f);

    return 0;
}

// 函数定义
/* 空2 答案 */
int factorial(int n)
{
    int r = 1;
    for (int k = 2; k <= n; k++)
        r *= k;
    return r;
}
