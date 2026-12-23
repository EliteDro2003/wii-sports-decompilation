#ifndef MSL_PRINTF_H
#define MSL_PRINTF_H
#include <stdarg.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

// Writes characters. Returns NULL when it fails. The name is a guess.
typedef void* (*__WriteProc)(void* arg, const char* str, size_t len);

// The argument of __StringWrite(). The names are guesses.
typedef struct __OutStr {
    char* str;       // at 0x0
    size_t max_len;  // at 0x4
    size_t len;      // at 0x8
} __OutStr;

int __pformatter(__WriteProc write, void* arg, const char* format,
                 va_list args);
void* __FileWrite(void* arg, const char* str, size_t len);
void* __StringWrite(void* arg, const char* str, size_t len);

int vprintf(const char*, va_list);
int sprintf(char*, const char*, ...);
int snprintf(char*, size_t, const char*, ...);
int vsprintf(char*, const char*, va_list);
int vsnprintf(char*, size_t, const char*, va_list);

#ifdef __cplusplus
}
#endif
#endif
