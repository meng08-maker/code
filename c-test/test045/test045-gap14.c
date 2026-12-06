#include <stdio.h>
// 函数声明
int getSum(int n);

int main(void)
{
    int m, s;

    scanf("%d", &m);
    // 函数调用
    /* 空1 答案 */
    s = getSum(m);
    printf("%d\n", s);

    return 0;
}

// 函数定义
/* 空2 答案 */
int getSum(int n)
{
    int v, s = 0;
    for (int i = 0; i < n; i++)
    {
        scanf("%d", &v);
        s += v;
    }
    return s;
}
