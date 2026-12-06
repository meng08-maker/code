#include <stdio.h>
#include <stdlib.h>

void move(int a[], int n, int m)
{
    int b[100];
    for (int i = 0; i < n; i++) {
        b[(i + m) % n] = a[i];
    }
    for (int i = 0; i < n; i++) {
        a[i] = b[i];
    }
}

int main()
{
    int n, m, a[100];
    scanf("%d %d", &n, &m);
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    move(a, n, m);
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            printf(" ");
        }
        printf("%d", a[i]);
    }
    printf("\n");
    return 0;
}
