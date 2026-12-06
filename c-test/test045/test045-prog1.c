#include <stdio.h>
#include <stdlib.h>



int main() {

    int n;
    scanf("%d", &n);
    long long total = 0;
    for (int i = 1; i <= n; i++) {
        long long part = 0;
        for (int j = 1; j <= i; j++) {
            part += j;
        }
        total += part;
    }
    printf("%lld\n", total);
    return 0;
}
