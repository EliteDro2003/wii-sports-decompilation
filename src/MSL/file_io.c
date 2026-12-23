#include <stdio.h>

#include <internal/alloc.h>
#include <internal/ansi_files.h>
#include <internal/buffer_io.h>

int fclose(FILE* file) {
    int flushResult;
    int closeResult;

    if (file == NULL) {
        return EOF;
    }

    if (file->mode.file_kind == __closed_file) {
        return 0;
    }

    flushResult = fflush(file);
    closeResult = file->close_proc(file->handle);

    file->mode.file_kind = __closed_file;
    file->handle = 0;

    if (file->state.free_buffer) {
        free(file->buffer);
    }

    return flushResult || closeResult ? EOF : 0;
}

int fflush(FILE* file) {
    u32 position;

    if (file == NULL) {
        return __flush_all();
    }

    if (file->state.error || file->mode.file_kind == __closed_file) {
        return EOF;
    }

    if (file->mode.io_mode == __read) {
        return 0;
    }

    if (file->state.io_state >= __rereading) {
        file->state.io_state = __reading;
    }

    if (file->state.io_state == __reading) {
        file->buffer_len = 0;
    }

    if (file->state.io_state != __writing) {
        file->state.io_state = __neutral;
        return 0;
    }

    if (file->mode.file_kind != __disk_file) {
        position = 0;
    } else {
        position = ftell(file);
    }

    if (__flush_buffer(file, NULL) != 0) {
        file->state.error = TRUE;
        file->buffer_len = 0;
        return EOF;
    }

    file->state.io_state = __neutral;
    file->position = position;
    file->buffer_len = 0;
    return 0;
}
