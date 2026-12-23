#ifndef MSL_STRTOUL_H
#define MSL_STRTOUL_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// What a read function is asked to do. The names are guesses.
#define __GetChar 0
#define __UngetChar 1

// Reads one character, or puts "c" back
typedef int (*__ReadProc)(void* arg, int c, int action);

u32 __strtoul(int base, int max_width, __ReadProc read, void* arg,
              int* chars_scanned, BOOL* negative, BOOL* overflow);
u64 __strtoull(int base, int max_width, __ReadProc read, void* arg,
               int* chars_scanned, BOOL* negative, BOOL* overflow);

#ifdef __cplusplus
}
#endif
#endif
