#include <internal/mem.h>
#include <internal/mem_funcs.h>

// Shorter copies are not worth the word-sized loops
#define MIN_LONG_COPY 32

void* memmove(void* dst, const void* src, size_t n) {
    const u8* s;
    u8* d;
    int reverse = (u32)src < (u32)dst;

    if (n >= MIN_LONG_COPY) {
        if (((u32)dst ^ (u32)src) & 3) {
            if (!reverse) {
                __copy_longs_unaligned(dst, src, n);
            } else {
                __copy_longs_rev_unaligned(dst, src, n);
            }
        } else {
            if (!reverse) {
                __copy_longs_aligned(dst, src, n);
            } else {
                __copy_longs_rev_aligned(dst, src, n);
            }
        }

        return dst;
    }

    if (!reverse) {
        s = (const u8*)src - 1;
        d = (u8*)dst - 1;
        n++;

        while (--n) {
            *++d = *++s;
        }
    } else {
        s = (const u8*)src + n;
        d = (u8*)dst + n;
        n++;

        while (--n) {
            *--d = *--s;
        }
    }

    return dst;
}

void* memchr(const void* src, int c, size_t n) {
    const u8* p;
    u32 target = (u8)c;

    p = (const u8*)src - 1;
    n++;

    while (--n) {
        if (*++p == target) {
            return (void*)p;
        }
    }

    return NULL;
}

void* __memrchr(const void* src, int c, size_t n) {
    const u8* p;
    u32 target = (u8)c;

    p = (const u8*)src + n;
    n++;

    while (--n) {
        if (*--p == target) {
            return (void*)p;
        }
    }

    return NULL;
}

int memcmp(const void* s1, const void* s2, size_t n) {
    const u8* p1;
    const u8* p2;

    p1 = (const u8*)s1 - 1;
    p2 = (const u8*)s2 - 1;
    n++;

    while (--n) {
        if (*++p1 != *++p2) {
            return *p1 < *p2 ? -1 : 1;
        }
    }

    return 0;
}
