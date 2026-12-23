#include <internal/wchar_io.h>

int fwide(FILE* file, int mode) {
    if (file == NULL || file->mode.file_kind == __closed_file) {
        return 0;
    }

    switch (file->mode.file_orientation) {
    case __unoriented:
        if (mode > 0) {
            file->mode.file_orientation = __wide_oriented;
        } else if (mode < 0) {
            file->mode.file_orientation = __char_oriented;
        }

        break;

    case __wide_oriented:
        mode = 1;
        break;

    case __char_oriented:
        mode = -1;
        break;
    }

    return mode;
}
