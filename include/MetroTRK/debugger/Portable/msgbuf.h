#ifndef METROTRK_DEBUGGER_PORTABLE_MSGBUF_H
#define METROTRK_DEBUGGER_PORTABLE_MSGBUF_H
#include <types.h>

#include <MetroTRK/debugger/portable/mutex_TRK.h>
#ifdef __cplusplus
extern "C" {
#endif

#define kMessageBufferNum 3
#define kMessageBufferSize 2048 /* data block */ + 128 /* additional items */

typedef enum {
    kDSConnect = 1,
    kDSDisconnect,
    kDSReset,
    kDSVersions,
    kDSSupportMask,

    kDSOverride = 7,

    kDSReadMemory = 16,
    kDSWriteMemory,
    kDSReadRegisters,
    kDSWriteRegisters,

    kDSSetOption = 23,
    kDSContinue,
    kDSStep,
    kDSStop,

    // Sent by the nub. The names from here on are guesses.
    kDSReply = 0x80,

    kDSNotifyStopped = 0x90,
    kDSNotifyException,

    kDSWriteFile = 0xD0,
    kDSReadFile,
    kDSOpenFile,
    kDSCloseFile,
    kDSPositionFile
} TRKMessageCommand;

// Errors in a reply. The names are guesses.
typedef enum {
    kReplyNoError,
    kReplyError,
    kReplyBadLength,
    kReplyUnknownError,

    kReplyBadStep = 0x11,
    kReplyUnsupportedOption,
    kReplyInvalidMemory,
    kReplyInvalidRegister,
    kReplyExceptionInNub,
    kReplyNotStopped,

    kReplyOsError = 0x20,
    kReplyInvalidProcess,
    kReplyInvalidThread
} TRKReplyError;

// Options of the memory commands. The names are guesses.
typedef enum {
    kMemoryNoAccess = 0x2,
    kMemoryUserSpace = 0x8,
    kMemoryKeepAlignment = 0x40
} TRKMemoryOption;

// What to step. The names are guesses.
typedef enum {
    kStepIntoCount = 0x0,
    kStepIntoRange = 0x1,
    kStepOverCount = 0x10,
    kStepOverRange = 0x11
} TRKStepOption;

// Results of the file commands. The names are guesses.
typedef enum { kDSIONoError, kDSIOError, kDSIOEOF } TRKIOResult;

// Every message starts with a block of this size
#define kPacketSize 0x40

// The start of a message. Names of the members are guesses.
typedef struct TRKPacket {
    u32 length; // at 0x0
    u8 command; // at 0x4
    union {
        struct {
            u8 error;     // at 0x8
            u32 sequence; // at 0xC
        } reply;

        struct {
            u32 pc;          // at 0x8
            u32 instruction; // at 0xC
            u32 exceptionID; // at 0x10
        } notify;

        struct {
            u32 handle;     // at 0x8
            u16 dataLength; // at 0xC
        } access;

        struct {
            u8 mode; // at 0x8
            u8 UNK_0x9[0xC - 0x9];
            u16 pathLength; // at 0xC
        } open;

        struct {
            u32 handle; // at 0x8
        } close;

        struct {
            u32 handle;   // at 0x8
            u32 position; // at 0xC
            u8 mode;      // at 0x10
        } position;

        // The answer to the file commands
        struct {
            u32 handle;     // at 0x8
            u32 UNK_0xC;    // at 0xC
            u32 result;     // at 0x10
            u16 dataLength; // at 0x14
            u32 position;   // at 0x18
        } file;

        struct {
            u8 option; // at 0x8
            u8 UNK_0x9[0xC - 0x9];
            u8 value; // at 0xC
        } setOption;

        struct {
            u8 option; // at 0x8
            u8 UNK_0x9[0xC - 0x9];
            u8 count; // at 0xC
            u8 UNK_0xD[0x10 - 0xD];
            u32 start; // at 0x10
            u32 end;   // at 0x14
        } step;

        struct {
            u8 set; // at 0x8
            u8 UNK_0x9[0xC - 0x9];
            u16 first; // at 0xC
            u16 UNK_0xE;
            u16 last; // at 0x10
        } registers;

        struct {
            u8 options; // at 0x8
            u8 UNK_0x9[0xC - 0x9];
            u16 length; // at 0xC
            u16 UNK_0xE;
            u32 addr; // at 0x10
        } memory;

        u32 words[(kPacketSize - 0x8) / sizeof(u32)];
    } u; // at 0x8
} TRKPacket;

typedef struct TRKMessageBuffer {
    TRKMutex mutex;                         // at 0x0
    BOOL used;                              // at 0x4
    unsigned int size;                      // at 0x8
    unsigned int pos;                       // at 0xC
    unsigned char data[kMessageBufferSize]; // at 0x10
} TRKMessageBuffer;

#define TRKMessageBufferGet(buf, type, offset) (*(type*)(buf->data + offset))

extern TRKMessageBuffer gTRKMsgBufs[kMessageBufferNum];

DSError TRKReadBuffer_ui32(TRKMessageBuffer* buf, unsigned int* dst, int n);
DSError TRKReadBuffer_ui8(TRKMessageBuffer* buf, unsigned char* dst, int n);

DSError TRKReadBuffer1_ui64(TRKMessageBuffer* buf, unsigned long long* dst);
DSError TRKReadBuffer1_ui32(TRKMessageBuffer* buf, unsigned int* dst);
DSError TRKReadBuffer1_ui8(TRKMessageBuffer* buf, unsigned char* dst);

DSError TRKAppendBuffer_ui32(TRKMessageBuffer* buf, const unsigned int* x,
                             int n);
DSError TRKAppendBuffer_ui8(TRKMessageBuffer* buf, const unsigned char* x,
                            int n);

DSError TRKAppendBuffer1_ui32(TRKMessageBuffer* buf, unsigned int x);
DSError TRKAppendBuffer1_ui8(TRKMessageBuffer* buf, unsigned char x);
DSError TRKAppendBuffer1_ui64(TRKMessageBuffer* buf, unsigned long long x);

DSError TRKReadBuffer(TRKMessageBuffer* buf, void* dst, unsigned int n);
DSError TRKAppendBuffer(TRKMessageBuffer* buf, const void* src, unsigned int n);
DSError TRKSetBufferPosition(TRKMessageBuffer* buf, unsigned int pos);
void TRKResetBuffer(TRKMessageBuffer* buf, BOOL save);
void TRKReleaseBuffer(int i);
TRKMessageBuffer* TRKGetBuffer(int i);
DSError TRKGetFreeBuffer(int* id, TRKMessageBuffer** buffer);
DSError TRKInitializeMessageBuffers(void);

#ifdef __cplusplus
}
#endif
#endif
