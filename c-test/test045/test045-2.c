#include <stdio.h>
#include <stdlib.h>



int main() {

    int n;
    scanf("%d", &n);
    int original = n;
    int reversed = 0;
    while (n > 0) {
        reversed = reversed * 10 + n % 10;
        n /= 10;
    }
    if (reversed == original) {
        printf("1\n");
    } else {
        printf("0\n");
    }
    return 0;
}
