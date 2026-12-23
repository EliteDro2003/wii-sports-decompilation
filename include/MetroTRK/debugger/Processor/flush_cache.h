#ifndef METROTRK_DEBUGGER_PROCESSOR_FLUSH_CACHE_H
#define METROTRK_DEBUGGER_PROCESSOR_FLUSH_CACHE_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

void TRK_flush_cache(void* addr, size_t size);

#ifdef __cplusplus
}
#endif
#endif
