#include <MetroTRK.h>

#include <revolution/OS.h>

// Called without the marker of a variadic call
typedef void (*PrintFunc)(const char* str);

static int usr_putc_serial(char c) {
    BOOL connected = GetTRKConnected();
    char str[2];

    str[0] = c;
    str[1] = '\0';

    // Print with OSReport() instead of through the debugger
    SetTRKConnected(FALSE);
    ((PrintFunc)OSReport)(str);
    SetTRKConnected(connected);
    return 0;
}

int usr_puts_serial(const char* msg) {
    int err = 0;
    char c;

    while (err == 0 && (c = *msg++) != '\0') {
        err = usr_putc_serial(c);
    }

    return err;
}

void usr_put_initialize(void) {}
