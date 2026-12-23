#ifndef MSL_CONSOLE_IO_H
#define MSL_CONSOLE_IO_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

int __read_console(u32, char*, size_t*, void*);
int __write_console(u32, char*, size_t*, void*);
int __close_console(u32);

#ifdef __cplusplus
}
#endif
#endif
