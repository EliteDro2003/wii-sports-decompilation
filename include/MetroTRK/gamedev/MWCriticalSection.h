#ifndef METROTRK_GAMEDEV_MWCRITICALSECTION_H
#define METROTRK_GAMEDEV_MWCRITICALSECTION_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct MWCriticalSection {
    BOOL enabled; // at 0x0
} MWCriticalSection;

void MWInitializeCriticalSection(MWCriticalSection* section);
void MWEnterCriticalSection(MWCriticalSection* section);
void MWExitCriticalSection(MWCriticalSection* section);

#ifdef __cplusplus
}
#endif
#endif
