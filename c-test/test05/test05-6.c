//
// Created by meng deao on 2026/11/30.
//
#include <stdio.h>
#include <stdlib.h>

void swap(int *a, int len);
void print(const int *a, int len);

int main(int argc, char *argv[]) {
    int num = 0;
    scanf("%d", &num);
    int *a = malloc((num*sizeof(int)));
    for (int i = 0; i < num; i++) {
        scanf("%d", &a[i]);
    }
    swap(a, num);
    print(a, num);
    free(a);
    return 0;
}

void swap(int *a, int len) {
    for (int i = 0; i < len; i++) {
        for (int j = i; j < len; j++) {
            if (a[i] < a[j]) {
                int temp = a[i];
                a[i] = a[j];
                a[j] = temp;
            }
        }
    }
}

void print(const int *a, int len) {
    for (int i = 0; i < len; i++) {
        printf("%d ", a[i]);
    }
}