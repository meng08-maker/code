#include <stdio.h>
#include <math.h>
// 函数声明
int isPrime(int n);

int main(void)
{
    int x;

    scanf("%d", &x);
    // 函数调用
    /* 空1 答案 */
    if (isPrime(x))
        printf("ok\n");
    else
        printf("error\n");

    return 0;
}

// 函数定义
/* 空2 答案 */
int isPrime(int n)
{
    if (n < 2)
        return 0;
    for (int i = 2; i * i <= n; i++)
        if (n % i == 0)
            return 0;
    return 1;
}
