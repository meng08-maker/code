#include <stdio.h>
// 函数声明
double total(int n);

int main(void)
{
    int m;
    double sum;

    scanf("%d", &m);
    // 函数调用
    /* 空1 答案 */
    sum = total(m);
    printf("%.3f\n", sum);

    return 0;
}

// 函数定义
/* 空2 答案 */
double total(int n)
{
    double s = 0;
    int sign = 1;
    for (int i = 1; i <= n; i++)
    {
        s += sign * 1.0 / i;
        sign = -sign;
    }
    return s;
}
