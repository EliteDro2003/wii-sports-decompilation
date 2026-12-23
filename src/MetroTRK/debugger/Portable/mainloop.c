#include <MetroTRK.h>

// In .sbss, but reached with a full address
#pragma section RW ".sdata" ".sbss" data_mode = far_abs
DECL_SECTION(".sdata") volatile u8* gTRKInputPendingPtr;

void TRKNubMainLoop(void) {
    TRKEvent event;
    BOOL quit = FALSE;
    BOOL checkedInput = FALSE;

    while (!quit) {
        if (TRKGetNextEvent(&event)) {
            checkedInput = FALSE;

            switch (event.type) {
            case kEventNone:
                break;
            case kEventMessage:
                TRKDispatchMessage(TRKGetBuffer(event.buffer));
                break;
            case kEventWait:
                quit = TRUE;
                break;
            case kEventException:
            case kEventBreakpoint:
                TRKTargetInterrupt(&event);
                break;
            case kEventSupportRequest:
                TRKTargetSupportRequest();
                break;
            }

            TRKDestructEvent(&event);
        } else if (!checkedInput || *gTRKInputPendingPtr != 0) {
            checkedInput = TRUE;
            TRKGetInput();
        } else {
            if (!TRKTargetStopped()) {
                TRKTargetContinue();
            }

            checkedInput = FALSE;
        }
    }
}
