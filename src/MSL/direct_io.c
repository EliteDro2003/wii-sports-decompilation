#include <stdio.h>

#include <internal/buffer_io.h>
#include <internal/direct_io.h>
#include <internal/mem.h>
#include <internal/misc_io.h>

size_t __fwrite(const void* ptr, size_t size, size_t count, FILE* file) {
    char* src;
    size_t chunk;
    size_t left;
    size_t written;
    char* newline;
    int buffered;

    if (fwide(file, 0) == 0) {
        fwide(file, -1);
    }

    left = size * count;

    if (left == 0 || file->state.error ||
        file->mode.file_kind == __closed_file) {
        return 0;
    }

    if (file->mode.file_kind == __console_file) {
        __stdio_atexit();
    }

    buffered = !file->mode.binary_io ||
               file->mode.buffer_mode == __fully_buffered ||
               file->mode.buffer_mode == __line_buffered;

    if (file->state.io_state == __neutral) {
        if (file->mode.io_mode & __write) {
            if (file->mode.io_mode & __append) {
                if (_fseek(file, 0, SEEK_END) != 0) {
                    return 0;
                }
            }

            file->state.io_state = __writing;
            __prep_buffer(file);
        }
    }

    if (file->state.io_state != __writing) {
        file->state.error = TRUE;
        file->buffer_len = 0;
        return 0;
    }

    src = (char*)ptr;
    written = 0;

    if (left != 0 && (file->buffer_ptr != file->buffer || buffered)) {
        file->buffer_len =
            file->buffer_size - (file->buffer_ptr - file->buffer);

        do {
            newline = NULL;
            chunk = file->buffer_len;

            if (chunk > left) {
                chunk = left;
            }

            if (file->mode.buffer_mode == __line_buffered && chunk != 0) {
                newline = (char*)__memrchr(src, '\n', chunk);

                if (newline != NULL) {
                    chunk = newline + 1 - src;
                }
            }

            if (chunk != 0) {
                memcpy(file->buffer_ptr, src, chunk);

                src += chunk;
                left -= chunk;
                file->buffer_ptr += chunk;
                file->buffer_len -= chunk;
            }

            if (file->buffer_len == 0 || newline != NULL ||
                file->mode.buffer_mode == __unbuffered) {
                if (__flush_buffer(file, NULL) != 0) {
                    file->state.error = TRUE;
                    file->buffer_len = 0;
                    left = 0;
                    break;
                }
            }

            written += chunk;
        } while (left != 0 && buffered);
    }

    // Without a buffer the data goes out as if it were the buffer
    if (left != 0 && !buffered) {
        char* buffer = file->buffer;
        size_t bufferSize = file->buffer_size;

        file->buffer = src;
        file->buffer_size = left;
        file->buffer_ptr = src + left;

        if (__flush_buffer(file, &chunk) != 0) {
            file->state.error = TRUE;
            file->buffer_len = 0;
        } else {
            written += chunk;
        }

        file->buffer = buffer;
        file->buffer_size = bufferSize;
        __prep_buffer(file);
        file->buffer_len = 0;
    }

    if (file->mode.buffer_mode != __fully_buffered) {
        file->buffer_len = 0;
    }

    return written / size;
}
