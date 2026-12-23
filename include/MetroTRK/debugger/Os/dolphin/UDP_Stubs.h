#ifndef METROTRK_DEBUGGER_OS_DOLPHIN_UDP_STUBS_H
#define METROTRK_DEBUGGER_OS_DOLPHIN_UDP_STUBS_H
#include <types.h>

#include <revolution/OS.h>
#ifdef __cplusplus
extern "C" {
#endif

int udp_cc_initialize(volatile u8** pendingFlag, OSInterruptHandler handler);
int udp_cc_shutdown(void);
int udp_cc_open(void);
int udp_cc_close(void);
int udp_cc_read(void* dst, u32 n);
int udp_cc_write(const void* src, u32 n);
int udp_cc_peek(void);
int udp_cc_pre_continue(void);
int udp_cc_post_stop(void);

#ifdef __cplusplus
}
#endif
#endif
