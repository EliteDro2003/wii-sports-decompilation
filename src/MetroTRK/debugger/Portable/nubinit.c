#include <MetroTRK.h>

BOOL gTRKBigEndian;

static DSError TRKInitializeEndian(void) {
    u8 bytes[4];
    u32 value;
    DSError err = kNoError;

    gTRKBigEndian = TRUE;

    bytes[0] = 0x12;
    bytes[1] = 0x34;
    bytes[2] = 0x56;
    bytes[3] = 0x78;
    value = *(u32*)bytes;

    if (value == 0x12345678) {
        gTRKBigEndian = TRUE;
    } else if (value == 0x78563412) {
        gTRKBigEndian = FALSE;
    } else {
        err = kUnknownEndian;
    }

    return err;
}

DSError TRKInitializeNub(void) {
    DSError err = TRKInitializeEndian();
    DSError uartErr;

    if (err == kNoError) {
        usr_put_initialize();
    }

    if (err == kNoError) {
        err = TRKInitializeEventQueue();
    }

    if (err == kNoError) {
        err = TRKInitializeMessageBuffers();
    }

    if (err == kNoError) {
        err = TRKInitializeDispatcher();
    }

    InitializeProgramEndTrap();

    if (err == kNoError) {
        err = TRKInitializeSerialHandler();
    }

    if (err == kNoError) {
        err = TRKInitializeTarget();
    }

    if (err == kNoError) {
        uartErr = TRKInitializeIntDrivenUART(57600, 1, 0, &gTRKInputPendingPtr);
        TRKTargetSetInputPendingPtr(gTRKInputPendingPtr);

        if (uartErr != kNoError) {
            err = uartErr;
        }
    }

    return err;
}

DSError TRKTerminateNub(void) {
    TRKTerminateSerialHandler();
    return kNoError;
}

void TRKNubWelcome(void) {
    TRK_board_display("MetroTRK for Revolution v0.1");
}
