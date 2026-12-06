#include <stdio.h>

int main(void)
{
    int i, j, t[3][3], sum = 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            scanf("%d", &t[i][j]);
    /* 填空区答案 */
    for (i = 0; i < 3; i++)
        for (j = 0; j <= i; j++)
            sum += t[i][j];
    printf("%d\n", sum);

    return 0;
}
