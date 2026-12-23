#ifndef MSL_WPRINTF_H
#define MSL_WPRINTF_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Writes characters. Returns NULL when it fails. The name is a guess.
typedef void* (*__wWriteProc)(void* arg, const wchar_t* str, size_t len);

// The argument of __wStringWrite(). The names are guesses.
typedef struct __wOutStr {
    wchar_t* str;    // at 0x0
    size_t max_len;  // at 0x4
    size_t len;      // at 0x8
} __wOutStr;

int __wpformatter(__wWriteProc write, void* arg, const wchar_t* format,
                  va_list args);
void* __wStringWrite(void* arg, const wchar_t* str, size_t len);

int vswprintf(wchar_t*, size_t, const wchar_t*, va_list);
int swprintf(wchar_t*, size_t, const wchar_t*, ...);

#ifdef __cplusplus
}
#endif
#endif
