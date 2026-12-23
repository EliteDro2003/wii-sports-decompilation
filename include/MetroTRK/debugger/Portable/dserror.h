#ifndef METROTRK_DEBUGGER_PORTABLE_DSERROR_H
#define METROTRK_DEBUGGER_PORTABLE_DSERROR_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// The names of the values below 0x0100 and of the values after kInvalidMemory are guesses
typedef enum {
    kNoError = 0x0000,
    kUnknownEndian = 0x0001,
    kInvalidParameter = 0x0002,
    kMsgQueueFull = 0x0100,
    kMsgBufUnavailable = 0x0300,
    kMsgWriteOverflow = 0x0301,
    kMsgReadOverflow = 0x0302,
    kMsgInvalid = 0x500,
    kInvalidMemory = 0x0700,
    kInvalidRegister = 0x0701,
    kExceptionInNub = 0x0702,
    kUnsupportedOption = 0x0703,
    kInvalidProcess = 0x0704,
    kInvalidThread = 0x0705,
    kOsError = 0x0706,
    kNoReply = 0x0800,
} DSError;

#ifdef __cplusplus
}
#endif
#endif
