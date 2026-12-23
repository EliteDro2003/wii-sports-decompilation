#ifndef METROTRK_DEBUGGER_OS_DOLPHIN_TARGET_OPTIONS_H
#define METROTRK_DEBUGGER_OS_DOLPHIN_TARGET_OPTIONS_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

void SetUseSerialIO(u8 use);
u8 GetUseSerialIO(void);

#ifdef __cplusplus
}
#endif
#endif
