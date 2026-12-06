#include <stdio.h>

float minmax(float a[], int n, float *p, float *q)
{
    float sum = 0, *pi = a;
    *p = a[0];
    *q = a[0];
    while (pi < a + n) {
        sum += *pi;
        if (*p < *pi)
            *p = *pi;
        else if (*q > *pi)
            *q = *pi;

        pi++;
    }
    return sum / n;
}

int main()
{
    float minmax(float a[], int n, float *p, float *q);
    float arr[100], max, min, average;
    int n, i;
    scanf("%d", &n);
    for (i = 0; i < n; i++)
        scanf("%f", &arr[i]);

    average = minmax(arr, n, &max, &min);
    printf("average=%.2f, max=%.2f, min=%.2f\n", average, max, min);

    return 0;
}
