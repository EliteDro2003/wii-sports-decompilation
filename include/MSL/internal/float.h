#ifndef MSL_FLOAT_H
#define MSL_FLOAT_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DBL_MIN 2.2250738585072014e-308
#define DBL_MAX 1.7976931348623157e+308

extern unsigned long __float_nan[];
extern unsigned long __float_huge[];
extern unsigned long __double_huge[];

#ifdef __cplusplus
}
#endif
#endif
