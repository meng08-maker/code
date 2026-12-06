#include <stdio.h>
// 函数声明
int getLCM(int x, int y);

int main(void)
{
    int a, b, c;

    scanf("%d%d", &a, &b);
    // 函数调用
    // 调用函数 getLCM，计算 a 与 b 的最小公倍数，并存储在变量 c 中
    /* 空1 答案 */
    c = getLCM(a, b);
    printf("%d\n", c);

    return 0;
}

// 函数定义
/* 空2 答案 */
int getLCM(int x, int y)
{
    int m = x > y ? x : y;
    while (m % x != 0 || m % y != 0)
        m++;
    return m;
}
