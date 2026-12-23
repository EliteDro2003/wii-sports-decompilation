#ifndef MSL_BUFFER_IO_H
#define MSL_BUFFER_IO_H
#include <types.h>

#include <file_io.h>
#ifdef __cplusplus
extern "C" {
#endif

void __prep_buffer(FILE*);
int __flush_buffer(FILE*, size_t*);

#ifdef __cplusplus
}
#endif
#endif
