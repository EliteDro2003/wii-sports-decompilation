#include <math.h>

// The argument is widened and narrowed again before the absolute value is
// taken. The name of this helper is a guess.
static inline double fabs_narrowed(float x) {
    return fabs(x);
}

float fabsf(float x) {
    return fabs_narrowed((double)x);
}
