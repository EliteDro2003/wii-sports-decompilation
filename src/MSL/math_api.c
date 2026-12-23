#include <internal/fdlibm.h>
#include <math.h>

int __signbitd(double x) {
    return __HI(x) & 0x80000000;
}

int __fpclassifyd(double x) {
    switch (__HI(x) & 0x7FF00000) {
    case 0x7FF00000:
        if ((__HI(x) & 0x000FFFFF) || __LO(x)) {
            return FP_NAN;
        }

        return FP_INFINITE;

    case 0:
        if ((__HI(x) & 0x000FFFFF) || __LO(x)) {
            return FP_SUBNORMAL;
        }

        return FP_ZERO;

    default:
        return FP_NORMAL;
    }
}
