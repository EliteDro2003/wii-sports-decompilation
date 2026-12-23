#include <math.h>

double scalbn(double x, int n) {
    int exp;
    double frac = frexp(x, &exp);

    exp += n;
    return ldexp(frac, exp);
}
