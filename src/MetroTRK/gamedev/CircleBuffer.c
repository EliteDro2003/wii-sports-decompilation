#include <MetroTRK/gamedev/CircleBuffer.h>

#include <string.h>

u32 CBGetBytesAvailableForRead(CircleBuffer* cb) {
    return cb->bytesToRead;
}

void CircleBufferInitialize(CircleBuffer* cb, void* buffer, u32 size) {
    cb->buffer = (u8*)buffer;
    cb->size = size;
    cb->readPtr = cb->buffer;
    cb->writePtr = cb->buffer;
    cb->bytesToRead = 0;
    cb->bytesToWrite = cb->size;
    MWInitializeCriticalSection(&cb->section);
}

int CircleBufferWriteBytes(CircleBuffer* cb, const void* src, u32 n) {
    u32 left;

    if (n > cb->bytesToWrite) {
        return -1;
    }

    MWEnterCriticalSection(&cb->section);

    // Bytes up to the end of the buffer
    left = cb->size - (cb->writePtr - cb->buffer);

    if (left >= n) {
        memcpy(cb->writePtr, src, n);
        cb->writePtr += n;
    } else {
        memcpy(cb->writePtr, src, left);
        memcpy(cb->buffer, (const u8*)src + left, n - left);
        cb->writePtr = cb->buffer + n - left;
    }

    if (cb->size == cb->writePtr - cb->buffer) {
        cb->writePtr = cb->buffer;
    }

    cb->bytesToWrite -= n;
    cb->bytesToRead += n;

    MWExitCriticalSection(&cb->section);
    return 0;
}

int CircleBufferReadBytes(CircleBuffer* cb, void* dst, u32 n) {
    u32 left;

    if (n > cb->bytesToRead) {
        return -1;
    }

    MWEnterCriticalSection(&cb->section);

    // Bytes up to the end of the buffer
    left = cb->size - (cb->readPtr - cb->buffer);

    if (n < left) {
        memcpy(dst, cb->readPtr, n);
        cb->readPtr += n;
    } else {
        memcpy(dst, cb->readPtr, left);
        memcpy((u8*)dst + left, cb->buffer, n - left);
        cb->readPtr = cb->buffer + n - left;
    }

    if (cb->size == cb->readPtr - cb->buffer) {
        cb->readPtr = cb->buffer;
    }

    cb->bytesToWrite += n;
    cb->bytesToRead -= n;

    MWExitCriticalSection(&cb->section);
    return 0;
}
