#ifndef METROTRK_DEBUGGER_PROCESSOR_TARGSUPP_H
#define METROTRK_DEBUGGER_PROCESSOR_TARGSUPP_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// The debugger on the PC does the work: these only trap into the nub. The
// result is one of the kDSIO values.
u32 TRKAccessFile(int command, u32 handle, size_t* count, char* buffer);
u32 TRKOpenFile(int command, const char* path, u32 mode, u32* handle);
u32 TRKCloseFile(int command, u32 handle);
u32 TRKPositionFile(int command, u32 handle, u32* position, u32 mode);

#ifdef __cplusplus
}
#endif
#endif
