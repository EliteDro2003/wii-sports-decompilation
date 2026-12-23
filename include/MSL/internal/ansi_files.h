#ifndef MSL_ANSI_FILES_H
#define MSL_ANSI_FILES_H
#include <types.h>

#include <file_io.h>
#ifdef __cplusplus
extern "C" {
#endif

extern FILE __files[4];

#define stdin (&__files[0])
#define stdout (&__files[1])
#define stderr (&__files[2])

void __close_all(void);
int __flush_all(void);

#ifdef __cplusplus
}
#endif
#endif
