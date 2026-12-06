#include <stdio.h>
#include <stdlib.h>

void sum_diff(double op1, double op2, double *psum, double *pdiff)
{
    *psum = op1 + op2;
    *pdiff = op1 - op2;
}

int main()
{
    double op1, op2, psum, pdiff;
    scanf("%lf %lf", &op1, &op2);
    sum_diff(op1, op2, &psum, &pdiff);
    printf("%.1f %.1f\n", psum, pdiff);
    return 0;
}
