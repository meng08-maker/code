#include <stdio.h>
#include <stdlib.h>



int main() {

    int n;
    scanf("%d", &n);
    int a = 1, b = 2;
    int result;
    if (n == 1) {
        result = 1;
    } else if (n == 2) {
        result = 2;
    } else {
        for (int i = 3; i <= n; i++) {
            result = a + b;
            a = b;
            b = result;
        }
    }
    printf("%d\n", result);
    return 0;
}
