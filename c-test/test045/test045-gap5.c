#include <stdio.h>

int main(void)
{
    int t[5], x, i;
    for (i = 0; i < 5; i++)
        scanf("%d", &t[i]);
    scanf("%d", &x);
    /* 填空区答案 */
    int index = -1;
    for (i = 0; i < 5; i++)
        if (t[i] == x)
        {
            index = i;
            break;
        }
    printf("%d\n", index);

    return 0;
}
