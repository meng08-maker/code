#include <stdio.h>
#include <math.h>
// 函数声明
int isPrime(int n);
int getSum(int low, int high);

int main(void)
{
    int x, y, sum;

    scanf("%d%d", &x, &y);
    // 函数调用
    /* 空1 答案 */
    sum = getSum(x, y);
    printf("%d\n", sum);

    return 0;
}

// 函数 isPrime 的定义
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

// 函数 getSum 的定义
/* 空3 答案 */
int getSum(int low, int high)
{
    int s = 0;
    for (int i = low; i <= high; i++)
        if (isPrime(i))
            s += i;
    return s;
}
