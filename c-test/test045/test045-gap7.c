#include <stdio.h>

int main(void)
{
    char s1[5], s2[5];
    int i;

    for (i = 0; i < 5; i++)
        scanf("%c", &s1[i]);
    /* 填空区答案 */
    for (i = 0; i < 5; i++)
    {
        if (s1[i] >= 'a' && s1[i] <= 'z')
            s2[i] = s1[i] - 'a' + 'A';
        else if (s1[i] >= 'A' && s1[i] <= 'Z')
            s2[i] = s1[i] - 'A' + 'a';
        else
            s2[i] = s1[i];
    }

    for (i = 0; i < 5; i++)
        printf("%c", s2[i]);
    printf("\n");

    return 0;
}
