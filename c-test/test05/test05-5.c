//
// Created by meng deao on 2026/11/27.
//
#include <stdio.h>
#include <stdlib.h>

void find_and_count (int *a, int len);
void max_and_print (const int *count, int len);

int main(int argc, char *argv[]) {
    int num = 0;
    scanf("%d", &num);
    int *a = malloc(num*sizeof(int));
    for (int i = 0; i < num; i++) {
        scanf("%d", &a[i]);
    }
    find_and_count (a, num);
    free(a);
    return 0;
}

void find_and_count (int *a, int len) {
    int count[10] = {0};
    for (int i = 0; i < len; i++) {
        int t = 0;
        do{
            t = a[i]%10;
            count[t]++;
            a[i]/=10;
        }while(a[i] != 0);
    }
    max_and_print (count, 10);
}

void max_and_print (const int *count, int len) {
    int max = 0;
    for (int i = 0; i < len; i++) {
        if (count[i] > max) {
            max = count[i];
        }
    }
    for (int i = 0; i < len; i++) {
        if (max == count[i]) {
            printf("%d ",i);
        }
    }
}