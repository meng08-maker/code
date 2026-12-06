#include <stdio.h>

//*odd存储奇数和，*even存储偶数和
void sum(int x, int *odd, int *even)
{
    if (x % 2)
        *odd += x;
    else
        *even += x;
}

int main()
{
    int x, i, odd = 0, even = 0;
    for (i=0; i<10; i++) {
        scanf("%d", &x);
        sum(x, &odd, &even);
    }
    printf("%d, %d\n", odd, even);
    return 0;
}
