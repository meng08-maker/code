#include <stdio.h>
#include <stdlib.h>

void splitfloat(float x, int *intpart, float *fracpart)
{
    *intpart = (int)x;
    *fracpart = x - *intpart;
}

int main()
{
    float x;
    int intpart;
    float fracpart;
    scanf("%f", &x);
    splitfloat(x, &intpart, &fracpart);
    printf("%d %.2f\n", intpart, fracpart);
    return 0;
}
