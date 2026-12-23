#ifndef METROTRK_DEBUGGER_PROCESSOR_MPC_7XX_603E_H
#define METROTRK_DEBUGGER_PROCESSOR_MPC_7XX_603E_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Names of the type and of the members are guesses
typedef struct TRKRestoreFlags {
    u8 timeBase;    // at 0x0
    u8 decrementer; // at 0x1
    u8 UNK_0x2[7];  // at 0x2
} TRKRestoreFlags;

extern TRKRestoreFlags gTRKRestoreFlags;

void TRKSaveExtended1Block(void);
void TRKRestoreExtended1Block(void);

#ifdef __cplusplus
}
#endif
#endif
