#include <stdio.h>
#include <stdlib.h>



int main() {

    int n, m;
    int a[10], b[10];
    scanf("%d", &n);
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    scanf("%d", &m);
    for (int i = 0; i < m; i++) {
        scanf("%d", &b[i]);
    }
    int first = 1;
    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < m; j++) {
            if (a[i] == b[j]) {
                found = 1;
                break;
            }
        }
        if (!found) {
            if (!first) {
                printf(" ");
            }
            printf("%d", a[i]);
            first = 0;
        }
    }
    for (int i = 0; i < m; i++) {
        int found = 0;
        for (int j = 0; j < n; j++) {
            if (b[i] == a[j]) {
                found = 1;
                break;
            }
        }
        if (!found) {
            if (!first) {
                printf(" ");
            }
            printf("%d", b[i]);
            first = 0;
        }
    }
    printf("\n");
    return 0;
}
