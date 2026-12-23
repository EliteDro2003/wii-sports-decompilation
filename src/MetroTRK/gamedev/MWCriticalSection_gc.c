#include <MetroTRK/gamedev/MWCriticalSection.h>

#include <revolution/OS.h>

void MWInitializeCriticalSection(MWCriticalSection* section) {
#pragma unused(section)
}

void MWEnterCriticalSection(MWCriticalSection* section) {
    section->enabled = OSDisableInterrupts();
}

void MWExitCriticalSection(MWCriticalSection* section) {
    OSRestoreInterrupts(section->enabled);
}
