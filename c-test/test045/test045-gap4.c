#include <stdio.h>

int main(void)
{
    int t[6] = {50, 40, 30, 20, 10}, x, i;
    scanf("%d", &x);
    /* 填空区答案 */
    i = 5;
    while (i > 0 && t[i-1] < x)
    {
        t[i] = t[i-1];
        i--;
    }
    t[i] = x;

    for (i = 0; i < 6; i++)
        printf("%5d", t[i]);
    printf("\n");

    return 0;
}
