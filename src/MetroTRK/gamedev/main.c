#include <MetroTRK/gamedev/CircleBuffer.h>
#include <MetroTRK/gamedev/gdev_cc.h>

#include <revolution/NdevExi2AD.h>

#define RECV_BUFFER_SIZE 0x500

// Names of the errors are guesses
enum {
    kGdevNotInitialized = -10001,
    kGdevAlreadyOpen = -10005,
    kGdevReadFailed = -10009,
};

BOOL gIsInitialized;
CircleBuffer gRecvCB;
u8 gRecvBuf[RECV_BUFFER_SIZE];

// Only the loop is left. It printed the bytes in a debug build, maybe.
void OutputData(const void* data, int n) {
#pragma unused(data)
    int i;

    for (i = 0; i < n; i++) {
        ;
    }
}

int gdev_cc_initialize(volatile u8** pendingFlag, OSInterruptHandler handler) {
    DBInitComm((u8**)pendingFlag, handler);
    CircleBufferInitialize(&gRecvCB, gRecvBuf, sizeof(gRecvBuf));
    return 0;
}

int gdev_cc_shutdown(void) {
    return 0;
}

int gdev_cc_open(void) {
    if (gIsInitialized) {
        return kGdevAlreadyOpen;
    }

    gIsInitialized = TRUE;
    return 0;
}

int gdev_cc_close(void) {
    return 0;
}

int gdev_cc_read(void* dst, u32 n) {
    u8 buffer[RECV_BUFFER_SIZE];
    int want;
    int err = 0;
    u32 avail;

    if (!gIsInitialized) {
        return kGdevNotInitialized;
    }

    want = n;

    while (CBGetBytesAvailableForRead(&gRecvCB) < (u32)want) {
        err = 0;
        avail = DBQueryData();

        if (avail != 0) {
            err = DBRead(buffer, want);

            if ((u32)err == 0) {
                CircleBufferWriteBytes(&gRecvCB, buffer, avail);
            }
        }
    }

    if ((u32)err == 0) {
        CircleBufferReadBytes(&gRecvCB, dst, want);
    }

    return err;
}

int gdev_cc_write(const u8* src, int n) {
    int written;

    if (!gIsInitialized) {
        return kGdevNotInitialized;
    }

    while (n > 0) {
        written = DBWrite(src, n);

        if (written == 0) {
            break;
        }

        src += written;
        n -= written;
    }

    return 0;
}

int gdev_cc_pre_continue(void) {
    DBClose();
    return 0;
}

int gdev_cc_post_stop(void) {
    DBOpen();
    return 0;
}

int gdev_cc_peek(void) {
    u8 buffer[RECV_BUFFER_SIZE];
    int avail = DBQueryData();

    if (avail <= 0) {
        return 0;
    }

    if (DBRead(buffer, avail) == 0) {
        CircleBufferWriteBytes(&gRecvCB, buffer, avail);
    } else {
        return kGdevReadFailed;
    }

    return avail;
}

int gdev_cc_initinterrupts(void) {
    DBInitInterrupts();
    return 0;
}
