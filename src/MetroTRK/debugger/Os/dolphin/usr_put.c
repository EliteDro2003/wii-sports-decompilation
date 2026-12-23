#include <MetroTRK.h>

#include <revolution/OS.h>

void usr_puts_serial(const char* msg) {
    int err = 0;
    char c;

    while (err == 0 && (c = *msg++) != '\0') {
        BOOL connected = GetTRKConnected();
        char str[2];

        str[0] = c;
        str[1] = '\0';

        // Print with OSReport() instead of through the debugger
        SetTRKConnected(FALSE);
        OSReport(str);
        SetTRKConnected(connected);
        err = 0;
    }
}

void usr_put_initialize(void) {}
