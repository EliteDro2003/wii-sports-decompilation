#ifndef MSL_STRTOUL_H
#define MSL_STRTOUL_H
#include <types.h>

#include <internal/scanf.h>
#ifdef __cplusplus
extern "C" {
#endif

u32 __strtoul(int base, int max_width, __ReadProc read, void* arg,
              int* chars_scanned, BOOL* negative, BOOL* overflow);
u64 __strtoull(int base, int max_width, __ReadProc read, void* arg,
               int* chars_scanned, BOOL* negative, BOOL* overflow);

#ifdef __cplusplus
}
#endif
#endif
