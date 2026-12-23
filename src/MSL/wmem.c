#include <internal/mem.h>
#include <internal/wmem.h>

void* wmemcpy(void* dst, const void* src, size_t n) {
    return memcpy(dst, src, n * sizeof(wchar_t));
}

void* wmemchr(const void* src, wchar_t c, size_t n) {
    const wchar_t* p = (const wchar_t*)src;

    for (; n != 0; n--) {
        if (*p == c) {
            return (void*)p;
        }

        p++;
    }

    return NULL;
}
