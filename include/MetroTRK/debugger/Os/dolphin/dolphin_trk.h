#ifndef METROTRK_DEBUGGER_OS_DOLPHIN_DOLPHIN_TRK_H
#define METROTRK_DEBUGGER_OS_DOLPHIN_DOLPHIN_TRK_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#ifdef __cplusplus
extern "C" {
#endif

void InitMetroTRK(void);
void InitMetroTRK_BBA(void);

void EnableMetroTRKInterrupts(void);
u32 TRKTargetTranslate(u32 addr);
void __TRK_copy_vectors(void);
DSError TRKInitializeTarget(void);
void __TRK_reset(void);

#ifdef __cplusplus
}
#endif
#endif
