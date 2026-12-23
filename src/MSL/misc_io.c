#include <internal/ansi_files.h>
#include <internal/misc_io.h>

void __stdio_atexit(void) {
    __stdio_exit = __close_all;
}
