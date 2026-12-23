#include <MetroTRK.h>

// Names of the members are guesses. Most of them have no use here.
typedef struct TRKFramingState {
    int buffer;       // at 0x0
    int UNK_0x4;      // at 0x4
    int receiveState; // at 0x8
    BOOL isEscape;    // at 0xC
    int UNK_0x10[2];  // at 0x10
} TRKFramingState;

TRKFramingState gTRKFramingState;

int TRKTestForPacket(void) {
    u8 data[kMessageBufferSize];
    TRKPacket header;
    int id;
    TRKMessageBuffer* buf;
    int result;
    int left;

    if (TRKPollUART() <= 0) {
        return -1;
    }

    result = TRKGetFreeBuffer(&id, &buf);
    TRKSetBufferPosition(buf, 0);

    if (TRKReadUARTN(&header, kPacketSize) == kUARTNoError) {
        TRKAppendBuffer_ui8(buf, (u8*)&header, kPacketSize);
        result = id;
        left = header.length - kPacketSize;

        if (left > 0) {
            if (TRKReadUARTN(data, left) == kUARTNoError) {
                TRKAppendBuffer_ui8(buf, data, header.length);
            } else {
                TRKReleaseBuffer(result);
                result = -1;
            }
        }
    } else {
        // A bug: this is the error of TRKGetFreeBuffer(), not the buffer
        TRKReleaseBuffer(result);
        result = -1;
    }

    return result;
}

void TRKGetInput(void) {
    int buffer = TRKTestForPacket();

    if (buffer != -1) {
        TRKGetBuffer(buffer);
        TRKProcessInput(buffer);
    }
}

void TRKProcessInput(int buffer) {
    TRKEvent event;

    TRKConstructEvent(&event, kEventMessage);
    event.buffer = buffer;
    gTRKFramingState.buffer = -1;
    TRKPostEvent(&event);
}

DSError TRKInitializeSerialHandler(void) {
    gTRKFramingState.buffer = -1;
    gTRKFramingState.receiveState = 0;
    gTRKFramingState.isEscape = FALSE;
    return kNoError;
}

DSError TRKTerminateSerialHandler(void) {
    return kNoError;
}
