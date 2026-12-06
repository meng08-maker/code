#include <stdio.h>
#include <stdlib.h>

int main()
{
    int n, m;
    scanf("%d %d", &n, &m);
    int a[1000];
    for (int i = 0; i < n; i++) {
        a[i] = i + 1;
    }
    int count = n;
    int idx = 0;
    int cnt = 0;
    int last = 0;
    while (count > 0) {
        if (a[idx] != 0) {
            cnt++;
            if (cnt == m) {
                last = a[idx];
                a[idx] = 0;
                count--;
                cnt = 0;
            }
        }
        idx = (idx + 1) % n;
    }
    printf("%d\n", last);
    return 0;
}
