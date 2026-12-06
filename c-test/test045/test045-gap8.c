#include <stdio.h>

int main(void)
{
    int t[5], i, j, k, tmp;
    for (i = 0; i < 5; i++)
        scanf("%d", &t[i]);
    /* 填空区答案 */
    for (i = 0; i < 4; i++)
    {
        k = i;
        for (j = i + 1; j < 5; j++)
            if (t[j] > t[k])
                k = j;
        if (k != i)
        {
            tmp = t[i];
            t[i] = t[k];
            t[k] = tmp;
        }
    }

    for (i = 0; i < 5; i++)
        printf("%5d", t[i]);
    printf("\n");

    return 0;
}
