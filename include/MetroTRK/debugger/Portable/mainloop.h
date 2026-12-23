#ifndef METROTRK_DEBUGGER_PORTABLE_MAINLOOP_H
#define METROTRK_DEBUGGER_PORTABLE_MAINLOOP_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

extern volatile u8* gTRKInputPendingPtr;

void TRKNubMainLoop(void);

#ifdef __cplusplus
}
#endif
#endif
