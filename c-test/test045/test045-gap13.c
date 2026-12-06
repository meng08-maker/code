#include <stdio.h>
// 函数声明
int getMin(int n);

int main(void)
{
    int m, s;

    scanf("%d", &m);
    // 函数调用
    /* 空1 答案 */
    s = getMin(m);
    printf("%d\n", s);

    return 0;
}

// 函数定义
/* 空2 答案 */
int getMin(int n)
{
    int v, mn;
    scanf("%d", &mn);
    for (int i = 1; i < n; i++)
    {
        scanf("%d", &v);
        if (v < mn)
            mn = v;
    }
    return mn;
}
