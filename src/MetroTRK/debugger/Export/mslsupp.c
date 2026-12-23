#include <MetroTRK.h>

// Results of the I/O procedures of the C library. The names are guesses.
enum { __no_io_error, __io_error, __io_EOF };

int __read_console(u32 handle, char* buffer, size_t* count, void* ref) {
#pragma unused(handle)
#pragma unused(ref)
    size_t n;
    TRKIOResult result;

    if (!GetUseSerialIO()) {
        return __io_error;
    }

    if (!GetTRKConnected()) {
        return __io_error;
    }

    n = *count;
    result = TRKAccessFile(kDSReadFile, 0, &n, buffer);
    *count = n;

    switch ((u8)result) {
    case kDSIONoError:
        return __no_io_error;
    case kDSIOEOF:
        return __io_EOF;
    case kDSIOError:
    default:
        return __io_error;
    }
}

int __TRK_write_console(u32 handle, char* buffer, size_t* count, void* ref) {
#pragma unused(handle)
#pragma unused(ref)
    size_t n;
    TRKIOResult result;

    if (!GetUseSerialIO()) {
        return __io_error;
    }

    if (!GetTRKConnected()) {
        return __io_error;
    }

    n = *count;
    result = TRKAccessFile(kDSWriteFile, 1, &n, buffer);
    *count = n;

    switch ((u8)result) {
    case kDSIONoError:
        return __no_io_error;
    case kDSIOEOF:
        return __io_EOF;
    case kDSIOError:
    default:
        return __io_error;
    }
}
