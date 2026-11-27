//
// Created by meng deao on 2026/11/18.
//
#include <stdio.h>
#include <stdlib.h>

void sort_desc (int *arr, int len);
int dedup_desc (int *arr, int len);

int main(int argc, char const *argv[]) {
    int num1 = 0, num2 = 0;
    scanf("%d",&num1);
    int *a = (int *) malloc(num1*sizeof(int));
    for (int cnt = 0; cnt < num1; cnt++) {
        scanf("%d",&a[cnt]);
    }
    scanf("%d",&num2);
    int *b = (int *) malloc(num2*sizeof(int));
    for (int cnt = 0; cnt < num2; cnt++) {
        scanf("%d",&b[cnt]);
    }
    int num3 = num1 + num2;
    int *c = (int *) malloc(num3*sizeof(int));
    for (int cnt = 0; cnt < num1; cnt++) {
        c[cnt] = a[cnt];
    }
    for (int cnt = 0; cnt < num2; cnt++) {
        c[num1+cnt] = b[cnt];
    }

    int m = dedup_desc (c, num3);
    sort_desc (c, m);

    int i ;
    for (i = 0; i < m; i++) {
        printf("%d ", c[i]);
    }

    free(a);
    free(b);
    free(c);
    return 0;
}

void sort_desc (int *arr, int len) {
    if (arr == NULL || len == 0) return;

    int i, j;
    for (i = 0; i < len; i++) {
        for (j = i + 1; j < len; j++) {
            if (arr[i] < arr[j]) {
                int temp = arr[i];
                arr[i] = arr[j];
                arr[j] = temp;
            }
        }
    }
}

int dedup_desc (int *arr, int len) {
    if (arr == NULL || len <= 0) return 0;

    int k = 0 ;
    for (int i = 0; i < len; i++) {
        int j ;
        for (j = 0 ; j < k ; j++) {
            if (arr[i] == arr[j]) break;
        }
        if (j == k) {
            arr[k++] = arr[i];
        }
    }
    return k;
}