#include <revolution/OS.h>

#include <internal/console_io.h>

#define UART_BAUD_RATE 57600

// The library passes a baud rate that revolution/EUART does not take, so its
// header does not fit here.
extern int InitializeUART(u32 baudRate);
extern int WriteUARTN(const char* msg, u32 n);

// Defined in MetroTRK/debugger/Export/mslsupp
extern int __TRK_write_console(u32 handle, char* buffer, size_t* count,
                               void* ref);

static inline int init_uart(void) {
    static int initialized = FALSE;
    int error = 0;

    if (!initialized) {
        error = InitializeUART(UART_BAUD_RATE);

        if (error == 0) {
            initialized = TRUE;
        }
    }

    return error;
}

int __write_console(u32 handle, char* buffer, size_t* count, void* ref) {
    if (!(OSGetConsoleType() & OS_CONSOLE_MASK_TDEV)) {
        if (init_uart() != 0) {
            return 1;
        }

        if (WriteUARTN(buffer, *count) != 0) {
            *count = 0;
            return 1;
        }
    }

    __TRK_write_console(handle, buffer, count, ref);
    return 0;
}

int __close_console(u32 handle) {
#pragma unused(handle)
    return 0;
}
