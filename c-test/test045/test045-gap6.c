#include <stdio.h>

int main(void)
{
    int t[5], i, min, max, sum;
    for (i = 0; i < 5; i++)
        scanf("%d", &t[i]);
    /* 填空区答案 */
    sum = 0;
    min = t[0];
    max = t[0];
    for (i = 0; i < 5; i++)
    {
        sum += t[i];
        if (t[i] < min)
            min = t[i];
        if (t[i] > max)
            max = t[i];
    }
    printf("min=%d\n", min);
    printf("max=%d\n", max);
    printf("avg=%.1f\n", sum / 5.0);

    return 0;
}
