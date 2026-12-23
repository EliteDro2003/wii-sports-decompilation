#ifndef METROTRK_DEBUGGER_PORTABLE_SERPOLL_H
#define METROTRK_DEBUGGER_PORTABLE_SERPOLL_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#ifdef __cplusplus
extern "C" {
#endif

DSError TRKInitializeSerialHandler(void);
DSError TRKTerminateSerialHandler(void);
int TRKTestForPacket(void);
void TRKGetInput(void);
void TRKProcessInput(int buffer);

#ifdef __cplusplus
}
#endif
#endif
