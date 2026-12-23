#ifndef METROTRK_GAMEDEV_CIRCLEBUFFER_H
#define METROTRK_GAMEDEV_CIRCLEBUFFER_H
#include <types.h>

#include <MetroTRK/gamedev/MWCriticalSection.h>
#ifdef __cplusplus
extern "C" {
#endif

// Names of the members are guesses
typedef struct CircleBuffer {
    u8* readPtr;               // at 0x0
    u8* writePtr;              // at 0x4
    u8* buffer;                // at 0x8
    u32 size;                  // at 0xC
    u32 bytesToRead;           // at 0x10
    u32 bytesToWrite;          // at 0x14
    MWCriticalSection section; // at 0x18
} CircleBuffer;

u32 CBGetBytesAvailableForRead(CircleBuffer* cb);
void CircleBufferInitialize(CircleBuffer* cb, void* buffer, u32 size);
int CircleBufferWriteBytes(CircleBuffer* cb, const void* src, u32 n);
int CircleBufferReadBytes(CircleBuffer* cb, void* dst, u32 n);

#ifdef __cplusplus
}
#endif
#endif
