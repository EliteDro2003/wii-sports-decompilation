#ifndef METROTRK_DEBUGGER_EXPORT_MSLSUPP_H
#define METROTRK_DEBUGGER_EXPORT_MSLSUPP_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

int __read_console(u32 handle, char* buffer, size_t* count, void* ref);
int __TRK_write_console(u32 handle, char* buffer, size_t* count, void* ref);

#ifdef __cplusplus
}
#endif
#endif
