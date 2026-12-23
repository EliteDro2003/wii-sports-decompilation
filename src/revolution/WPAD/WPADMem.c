#include <revolution/OS.h>
#include <revolution/WPAD.h>

// Offset of the Mii data in the memory of the Wii Remote
#define WM_MEM_FACE_DATA_OFFSET 0x0FCA

s32 WPADReadMemoryAsync(s32 chan, void* dst, u16 size, u32 src,
                        WPADCallback cb) DECOMP_DONT_INLINE;

WPADMemBlock _wmb[WPAD_MAX_CONTROLLERS];

void ResultCallback(s32 chan, s32 result) {
    WPADCallback pCallback;

    _wmb[chan].at_0x00 = FALSE;

    pCallback = _wmb[chan].at_0x10;
    _wmb[chan].at_0x10 = NULL;
    if (pCallback != NULL) {
        pCallback(chan, result);
    }
}

s32 WPADReadFaceData(s32 chan, void* dst, u16 size, u32 src, WPADCallback cb) {
    BOOL enabled;
    s32 status;
    BOOL handshakeFinished;
    WPADCB* p = _wpdcb[chan];

    enabled = OSDisableInterrupts();
    status = p->status;
    handshakeFinished = p->handshakeFinished;

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!handshakeFinished) {
            status = WPAD_ERR_BUSY;
        } else if (!_wmb[chan].at_0x00) {
            _wmb[chan].at_0x00 = TRUE;
            _wmb[chan].at_0x10 = cb;
            OSRestoreInterrupts(enabled);

            return WPADReadMemoryAsync(
                chan, dst, size, src + WM_MEM_FACE_DATA_OFFSET, ResultCallback);
        } else {
            status = WPAD_ERR_BUSY;
        }
    }

    OSRestoreInterrupts(enabled);

    if (cb != NULL) {
        cb(chan, status);
    }

    return status;
}

s32 WPADReadMemoryAsync(s32 chan, void* dst, u16 size, u32 src,
                        WPADCallback cb) {
    WPADCB* p = _wpdcb[chan];
    BOOL enabled;
    BOOL handshakeFinished;
    s32 status;

    enabled = OSDisableInterrupts();
    status = p->status;
    handshakeFinished = p->handshakeFinished;
    OSRestoreInterrupts(enabled);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!handshakeFinished) {
            status = WPAD_ERR_BUSY;
        } else {
            status = WPADiSendReadData(&p->stdCmdQueue, dst, size, src, cb)
                         ? (s32)WPAD_ERR_OK
                         : (s32)WPAD_ERR_BUSY;
        }
    }

    if (status != WPAD_ERR_OK && cb != NULL) {
        cb(chan, status);
    }

    return status;
}
