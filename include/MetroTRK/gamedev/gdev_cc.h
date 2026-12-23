#ifndef METROTRK_GAMEDEV_GDEV_CC_H
#define METROTRK_GAMEDEV_GDEV_CC_H
#include <types.h>

#include <revolution/OS.h>
#ifdef __cplusplus
extern "C" {
#endif

int gdev_cc_initialize(volatile u8** pendingFlag, OSInterruptHandler handler);
int gdev_cc_shutdown(void);
int gdev_cc_open(void);
int gdev_cc_close(void);
int gdev_cc_read(void* dst, u32 n);
int gdev_cc_write(const u8* src, int n);
int gdev_cc_peek(void);
int gdev_cc_pre_continue(void);
int gdev_cc_post_stop(void);
int gdev_cc_initinterrupts(void);

void OutputData(const void* data, int n);

#ifdef __cplusplus
}
#endif
#endif
