#include <stdio.h>
#include <stdlib.h>

void findMax(int (*p)[5], int *pmax, int *prow, int *pcol)
{
    *pmax = p[0][0];
    *prow = 0;
    *pcol = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            if (p[i][j] > *pmax) {
                *pmax = p[i][j];
                *prow = i;
                *pcol = j;
            }
        }
    }
}

int main()
{
    int a[3][5];
    int max, row, col;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            scanf("%d", &a[i][j]);
        }
    }
    findMax(a, &max, &row, &col);
    printf("\xe6\x9c\x80\xe9\xab\x98\xe5\x88\x86\xe6\x98\xaf:%d\n", max);
    printf("\xe8\xa1\x8c\xe6\x95\xb0\xe6\x98\xaf:%d\n", row);
    printf("\xe5\x88\x97\xe6\x95\xb0\xe6\x98\xaf:%d\n", col);
    return 0;
}
