#ifndef METROTRK_DEBUGGER_PORTABLE_NOTIFY_H
#define METROTRK_DEBUGGER_PORTABLE_NOTIFY_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#ifdef __cplusplus
extern "C" {
#endif

DSError TRKDoNotifyStopped(int command);

#ifdef __cplusplus
}
#endif
#endif
