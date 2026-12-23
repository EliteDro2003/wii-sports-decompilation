#include <MetroTRK.h>

// Replaced when the program links a driver for the broadband adapter

__declspec(weak) int udp_cc_initialize(volatile u8** pendingFlag,
                                       OSInterruptHandler handler) {
#pragma unused(pendingFlag)
#pragma unused(handler)
    return -1;
}

__declspec(weak) int udp_cc_shutdown(void) {
    return -1;
}

__declspec(weak) int udp_cc_open(void) {
    return -1;
}

__declspec(weak) int udp_cc_close(void) {
    return -1;
}

__declspec(weak) int udp_cc_read(void* dst, u32 n) {
#pragma unused(dst)
#pragma unused(n)
    return 0;
}

__declspec(weak) int udp_cc_write(const void* src, u32 n) {
#pragma unused(src)
#pragma unused(n)
    return 0;
}

__declspec(weak) int udp_cc_peek(void) {
    return 0;
}

__declspec(weak) int udp_cc_pre_continue(void) {
    return -1;
}

__declspec(weak) int udp_cc_post_stop(void) {
    return -1;
}
