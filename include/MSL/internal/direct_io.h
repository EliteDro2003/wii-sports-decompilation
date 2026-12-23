#ifndef MSL_DIRECT_IO_H
#define MSL_DIRECT_IO_H
#include <types.h>

#include <file_io.h>
#ifdef __cplusplus
extern "C" {
#endif

size_t __fwrite(const void*, size_t, size_t, FILE*);

#ifdef __cplusplus
}
#endif
#endif
