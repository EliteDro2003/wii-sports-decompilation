#ifndef MSL_SCANF_H
#define MSL_SCANF_H
#include <stdarg.h>
#include <stddef.h>
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// What a read function is asked to do. The names are guesses.
#define __GetChar 0
#define __UngetChar 1
#define __TestForError 2

// Reads one character, or puts "c" back
typedef int (*__ReadProc)(void* arg, int c, int action);

// The argument of __StringRead(). The names are guesses.
typedef struct __InStr {
    const char* next; // at 0x0
    BOOL at_end;      // at 0x4
} __InStr;

int __StringRead(void* arg, int c, int action);

int __sformatter(__ReadProc read, void* arg, const char* format, va_list args,
                 BOOL secure);
int sscanf(const char*, const char*, ...);

#ifdef __cplusplus
}
#endif
#endif
