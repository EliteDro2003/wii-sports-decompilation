#include <stdio.h>

#include <internal/alloc.h>
#include <internal/ansi_files.h>
#include <internal/console_io.h>

#define CONSOLE_BUFFER_SIZE 256

static char stdin_buff[CONSOLE_BUFFER_SIZE];
static char stdout_buff[CONSOLE_BUFFER_SIZE];
static char stderr_buff[CONSOLE_BUFFER_SIZE];

#define CONSOLE_FILE(handle, io_mode, buffer_mode, buffer, next)               \
    {                                                                          \
        handle, {0, io_mode, buffer_mode, __console_file, __unoriented, 0},    \
            {__neutral, 0, 0, 0}, 0, {0}, 0, buffer, CONSOLE_BUFFER_SIZE,      \
            buffer, 0, 0, 0, 0, NULL, __read_console, __write_console,         \
            __close_console, NULL, next                                        \
    }

FILE __files[4] = {
    CONSOLE_FILE(0, __read, __line_buffered, stdin_buff, &__files[1]),
    CONSOLE_FILE(1, __write, __line_buffered, stdout_buff, &__files[2]),
    CONSOLE_FILE(2, __write, __unbuffered, stderr_buff, &__files[3]),
};

void __close_all(void) {
    FILE* file = &__files[0];
    FILE* last;

    while (file != NULL) {
        if (file->mode.file_kind != __closed_file) {
            fclose(file);
        }

        last = file;
        file = file->next_file;

        if (last->is_dynamically_allocated) {
            free(last);
        } else {
            last->mode.file_kind = __unavailable_file;

            if (file != NULL && file->is_dynamically_allocated) {
                last->next_file = NULL;
            }
        }
    }
}

int __flush_all(void) {
    int result = 0;
    FILE* file = &__files[0];

    while (file != NULL) {
        if (file->mode.file_kind != __closed_file && fflush(file) != 0) {
            result = EOF;
        }

        file = file->next_file;
    }

    return result;
}
