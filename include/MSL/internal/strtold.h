#ifndef MSL_STRTOLD_H
#define MSL_STRTOLD_H
#include <types.h>

#include <internal/scanf.h>
#ifdef __cplusplus
extern "C" {
#endif

long double __strtold(int max_width, __ReadProc read, void* arg,
                      int* chars_scanned, BOOL* overflow);
double atof(const char*);

#ifdef __cplusplus
}
#endif
#endif
