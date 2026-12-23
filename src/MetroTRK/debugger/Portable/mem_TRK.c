#include <MetroTRK.h>

DECL_SECTION(".init")
void* TRK_memcpy(void* dest, const void* src, size_t count) {
    const char* csrc = (const char*)src;
    char* cdest = (char*)dest;

    csrc--;
    cdest--;
    count++;

    while (--count) {
        *++cdest = *++csrc;
    }

    return dest;
}

DECL_SECTION(".init") void* TRK_memset(void* dest, int val, size_t count) {
    TRK_fill_mem(dest, val, count);
    return dest;
}

// https://decomp.me/scratch/xJC0Q
// The registers show that dst is reused, first as the count of unaligned bytes
// and then as the word pointer.
#define WORD_DST ((int*)dst)

void TRK_fill_mem(void* dst, int c, size_t count) {
    int work;
    char* bdst = (char*)dst;
    unsigned int cc = (unsigned char)c;

    bdst--;

    // Optimize when filling more than 32B
    if (count >= 32) {
        // How many bytes dest is word-unaligned
        dst = (void*)(~(unsigned int)bdst & 3);

        // Byte-store to hit word alignment
        if (dst) {
            count -= (unsigned int)dst;
            do {
                *++bdst = cc;
            } while (--((char*)dst));
        }

        // Build word-sized value
        if (cc) {
            cc = (cc << 24) | (cc << 16) | (cc << 8) | cc;
        }

        dst = bdst - 3;

        // 32-byte store
        if ((work = count / 32) != 0) {
            do {
                WORD_DST[1] = cc;
                WORD_DST[2] = cc;
                WORD_DST[3] = cc;
                WORD_DST[4] = cc;
                WORD_DST[5] = cc;
                WORD_DST[6] = cc;
                WORD_DST[7] = cc;
                WORD_DST[8] = cc;
                WORD_DST += 8;
            } while (--work);
        }

        // 4-byte (word) store
        if ((work = (count / 4) & 7) != 0) {
            do {
                *++WORD_DST = cc;
            } while (--work);
        }

        bdst = (char*)dst + 3;
        count &= 3;
    }

    // Remaining byte-copy, or caller specified < 32B store
    if (count > 0) {
        do {
            *++bdst = cc;
        } while (--count);
    }
}
