#ifndef METROTRK_DEBUGGER_PORTABLE_NUBINIT_H
#define METROTRK_DEBUGGER_PORTABLE_NUBINIT_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#ifdef __cplusplus
extern "C" {
#endif

extern BOOL gTRKBigEndian;

DSError TRKInitializeNub(void);
DSError TRKTerminateNub(void);
void TRKNubWelcome(void);

#ifdef __cplusplus
}
#endif
#endif
