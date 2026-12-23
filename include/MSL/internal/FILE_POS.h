#ifndef MSL_FILE_POS_H
#define MSL_FILE_POS_H
#include <types.h>

#include <file_io.h>
#ifdef __cplusplus
extern "C" {
#endif

int _fseek(FILE*, u32, int);
long int _ftell(FILE*);
long int ftell(FILE*);

#ifdef __cplusplus
}
#endif
#endif
