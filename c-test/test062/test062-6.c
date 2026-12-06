#include <stdio.h>
#include <stdlib.h>

void max_min(int a[], int n, int *pmax, int *pmin)
{
    *pmax = a[0];
    *pmin = a[0];
    for (int i = 1; i < n; i++) {
        if (a[i] > *pmax) {
            *pmax = a[i];
        }
        if (a[i] < *pmin) {
            *pmin = a[i];
        }
    }
}

int main()
{
    int n, a[100];
    scanf("%d", &n);
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    int max, min;
    max_min(a, n, &max, &min);
    printf("max = %d\nmin = %d\n", max, min);
    return 0;
}
