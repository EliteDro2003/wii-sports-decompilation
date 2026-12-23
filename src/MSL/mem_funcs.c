#include <internal/mem_funcs.h>

void __copy_longs_aligned(void* dst, const void* src, size_t n) {
    u8* d;
    u32* ld;
    const u8* s;
    u32 count;
    const u32* ls;
    u32 i;
    u8* d2;
    const u8* s2;

    // Bytes until the destination is word aligned
    i = -(u32)dst & 3;
    s = (const u8*)src - 1;
    d = (u8*)dst - 1;

    if (i) {
        n -= i;

        do {
            *++d = *++s;
        } while (--i);
    }

    ls = (const u32*)(s - 3);
    ld = (u32*)(d - 3);
    count = n / 32;

    if (count) {
        do {
            ld[1] = ls[1];
            ld[2] = ls[2];
            ld[3] = ls[3];
            ld[4] = ls[4];
            ld[5] = ls[5];
            ld[6] = ls[6];
            ld[7] = ls[7];
            *(ld += 8) = *(ls += 8);
        } while (--count);
    }

    i = (n / 4) & 7;

    if (i) {
        do {
            *++ld = *++ls;
        } while (--i);
    }

    s2 = (const u8*)ls + 3;
    d2 = (u8*)ld + 3;
    n &= 3;

    if (n) {
        do {
            *++d2 = *++s2;
        } while (--n);
    }
}

void __copy_longs_rev_aligned(void* dst, const void* src, size_t n) {
    const u8* s = (const u8*)src + n;
    u8* d = (u8*)dst + n;
    u32 i;

    i = (u32)d & 3;

    if (i) {
        n -= i;

        do {
            *--d = *--s;
        } while (--i);
    }

    i = n / 32;

    if (i) {
        do {
            ((u32*)d)[-1] = ((u32*)s)[-1];
            ((u32*)d)[-2] = ((u32*)s)[-2];
            ((u32*)d)[-3] = ((u32*)s)[-3];
            ((u32*)d)[-4] = ((u32*)s)[-4];
            ((u32*)d)[-5] = ((u32*)s)[-5];
            ((u32*)d)[-6] = ((u32*)s)[-6];
            ((u32*)d)[-7] = ((u32*)s)[-7];
            *((u32*)d -= 8) = *((u32*)s -= 8);
        } while (--i);
    }

    i = (n / 4) & 7;

    if (i) {
        do {
            *--((u32*)d) = *--((u32*)s);
        } while (--i);
    }

    n &= 3;

    if (n) {
        do {
            *--d = *--s;
        } while (--n);
    }
}

void __copy_longs_unaligned(void* dst, const void* src, size_t n) {
    u32 v1;
    u32 v2;
    u8* d;
    u32* ld;
    u32 count;
    const u8* s;
    u8* d2;
    const u8* s2;
    u32 i;
    u32 srcOffset;
    u32 leftShift;
    u32 rightShift;

    i = -(u32)dst & 3;
    s = (const u8*)src - 1;
    d = (u8*)dst - 1;

    if (i) {
        n -= i;

        do {
            *++d = *++s;
        } while (--i);
    }

    srcOffset = (u32)(s + 1) & 3;
    leftShift = srcOffset * 8;
    rightShift = 32 - leftShift;

    s -= srcOffset;
    ld = (u32*)(d - 3);
    count = n / 8;
    v1 = *(u32*)(s += 1);

    do {
        v2 = ((u32*)s)[1];
        ld[1] = (v1 << leftShift) | (v2 >> rightShift);
        v1 = *((u32*)s += 2);
        *(ld += 2) = (v2 << leftShift) | (v1 >> rightShift);
    } while (--count);

    if (n & 4) {
        v2 = *++((u32*)s);
        *++ld = (v1 << leftShift) | (v2 >> rightShift);
    }

    s2 = s + 3;
    d2 = (u8*)ld + 3;
    n &= 3;

    if (n) {
        s2 -= 4 - srcOffset;

        do {
            *++d2 = *++s2;
        } while (--n);
    }
}

void __copy_longs_rev_unaligned(void* dst, const void* src, size_t n) {
    u32 v1;
    u32 v2;
    u32 i;
    u32 srcOffset;
    u32 leftShift;
    u32 rightShift;
    const u8* s;
    u8* d;

    s = (const u8*)src + n;
    d = (u8*)dst + n;
    i = (u32)d & 3;

    if (i) {
        n -= i;

        do {
            *--d = *--s;
        } while (--i);
    }

    srcOffset = (u32)s & 3;
    leftShift = srcOffset * 8;
    rightShift = 32 - leftShift;

    s += 4 - srcOffset;
    i = n / 8;
    v1 = *--((u32*)s);

    do {
        v2 = ((u32*)s)[-1];
        ((u32*)d)[-1] = (v2 << leftShift) | (v1 >> rightShift);
        v1 = *((u32*)s -= 2);
        *((u32*)d -= 2) = (v1 << leftShift) | (v2 >> rightShift);
    } while (--i);

    if (n & 4) {
        v2 = *--((u32*)s);
        *--((u32*)d) = (v2 << leftShift) | (v1 >> rightShift);
    }

    n &= 3;

    if (n) {
        s += srcOffset;

        do {
            *--d = *--s;
        } while (--n);
    }
}
