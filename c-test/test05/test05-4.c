//
// Created by meng deao on 2026/11/27.
//
#include <stdio.h>

int main(void)
{
    int n;

    while (scanf("%d", &n) == 1) {
        int flag = 1;
        int i, j, x;

        for (i = 0; i < n; ++i) {
            for (j = 0; j < n; ++j) {
                scanf("%d", &x);
                if (i > j && x != 0) {
                    flag = 0;
                }
            }
        }

        puts(flag ? "YES" : "NO");
    }

    return 0;
}