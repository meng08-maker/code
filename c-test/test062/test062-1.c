#include <stdio.h>
#include <stdlib.h>

void Swap(int *x, int *y)
{
    int t = *x;
    *x = *y;
    *y = t;
}

int main()
{
    int a, b;
    scanf("%d %d", &a, &b);
    Swap(&a, &b);
    printf("%d %d\n", a, b);
    return 0;
}
