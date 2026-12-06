#include <stdio.h>
#include <stdlib.h>



int main() {

    double score;
    double sum = 0;
    double max = -1;
    double min = 1000;
    for (int i = 0; i < 10; i++) {
        scanf("%lf", &score);
        sum += score;
        if (score > max) {
            max = score;
        }
        if (score < min) {
            min = score;
        }
    }
    double avg = (sum - max - min) / 8;
    printf("%.2f\n", avg);
    return 0;
}
