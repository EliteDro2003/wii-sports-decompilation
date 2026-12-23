#include <errno.h>
#include <stdio.h>

#include <internal/buffer_io.h>

long int _ftell(FILE* file) {
    int undone = 0;
    u8 kind = file->mode.file_kind;
    int chars;
    u32 position;

    if (!(kind == __disk_file || kind == __console_file) || file->state.error) {
        errno = EFPOS;
        return -1;
    }

    if (file->state.io_state == __neutral) {
        return file->position;
    }

    chars = file->buffer_ptr - file->buffer;
    position = file->buffer_pos + chars;

    // Characters that were pushed back do not count
    if (file->state.io_state >= __rereading) {
        undone = file->state.io_state - __rereading + 1;
        position -= undone;
    }

    if (!file->mode.binary_io) {
        const u8* p = (const u8*)file->buffer;
        int n = chars - undone;

        while (n--) {
            if (*p++ == '\n') {
                position++;
            }
        }
    }

    return position;
}

long int ftell(FILE* file) {
    return _ftell(file);
}

int _fseek(FILE* file, u32 offset, int mode) {
    if (file->mode.file_kind != __disk_file || file->state.error) {
        errno = EFPOS;
        return -1;
    }

    if (file->state.io_state == __writing) {
        if (__flush_buffer(file, NULL) != 0) {
            file->state.error = TRUE;
            file->buffer_len = 0;
            errno = EFPOS;
            return -1;
        }
    }

    if (mode == SEEK_CUR) {
        mode = SEEK_SET;
        offset += _ftell(file);
    }

    if (mode != SEEK_END && file->mode.io_mode != (__read | __write) &&
        (file->state.io_state == __reading ||
         file->state.io_state == __rereading)) {
        if (offset >= file->position || offset < file->buffer_pos) {
            file->state.io_state = __neutral;
        } else {
            file->buffer_ptr = file->buffer + (offset - file->buffer_pos);
            file->buffer_len = file->position - offset;
            file->state.io_state = __reading;
        }
    } else {
        file->state.io_state = __neutral;
    }

    if (file->state.io_state == __neutral) {
        if (file->position_proc != NULL &&
            file->position_proc(file->handle, &offset, mode, file->ref_con)) {
            file->state.error = TRUE;
            file->buffer_len = 0;
            errno = EFPOS;
            return -1;
        }

        file->state.eof = FALSE;
        file->position = offset;
        file->buffer_len = 0;
    }

    return 0;
}
