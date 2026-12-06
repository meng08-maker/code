//
// Created by meng deao on 2026/11/30.
//
#include <stdio.h>
#include <stdlib.h>
int main () {
    int n = 0;
    scanf("%d", &n);
    int *a = malloc((n*sizeof(int)));
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    for (int i = 0; i < n / 2; i++) {
        int t = a[i];
        a[i] = a[n - 1 - i];
        a[n - 1 - i] = t;
    }
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            printf(" ");
        }
        printf("%d", a[i]);
    }
    printf("\n");
    free(a);
    return 0;
}
