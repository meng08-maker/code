#include <stdio.h>

int main(void)
{
    int i, j, t[3][5], row, col;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 5; j++)
            scanf("%d", &t[i][j]);
    // 以下为填空区答案
row = 0; col = 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 5; j++)
            if (t[i][j] < t[row][col])
            {
                row = i;
                col = j;
            }
    printf("t[%d][%d]=%d\n", row, col, t[row][col]);

    return 0;
}
