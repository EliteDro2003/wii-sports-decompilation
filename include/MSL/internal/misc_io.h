#ifndef MSL_MISC_IO_H
#define MSL_MISC_IO_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

extern void (*__stdio_exit)(void);

void __stdio_atexit(void);

#ifdef __cplusplus
}
#endif
#endif
