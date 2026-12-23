#include <internal/buffer_io.h>

void __prep_buffer(FILE* file) {
    file->buffer_ptr = file->buffer;
    file->buffer_len = file->buffer_size;
    file->buffer_len -= file->position & file->buffer_alignment;
    file->buffer_pos = file->position;
}

int __flush_buffer(FILE* file, size_t* written) {
    size_t len = file->buffer_ptr - file->buffer;
    int result;

    if (len != 0) {
        file->buffer_len = len;

        result = file->write_proc(file->handle, file->buffer, &file->buffer_len,
                                  file->ref_con);

        if (written != NULL) {
            *written = file->buffer_len;
        }

        if (result) {
            return result;
        }

        file->position += file->buffer_len;
    }

    __prep_buffer(file);
    return 0;
}
