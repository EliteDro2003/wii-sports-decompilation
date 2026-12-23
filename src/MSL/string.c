#include <string.h>

// Word-at-a-time test for a zero byte
#define CARRY_MASK 0x80808080
#define ONES_MASK 0xFEFEFEFF

char* strcpy(char* dst, const char* src) {
    u8* d = (u8*)dst;
    u8* s = (u8*)src;
    u32 align;
    u32 word;
    u32 test;

    if ((align = (u32)s & 3) == ((u32)d & 3)) {
        if (align != 0) {
            if ((*d = *s) == '\0') {
                return dst;
            }

            for (align = 3 - align; align != 0; align--) {
                if ((*++d = *++s) == '\0') {
                    return dst;
                }
            }

            d++;
            s++;
        }

        word = *(u32*)s;
        test = word + ONES_MASK;
        test &= ~word;

        if ((test & CARRY_MASK) == 0) {
            d -= 4;

            do {
                *++((u32*)d) = word;
                word = *++((u32*)s);
                test = word + ONES_MASK;
                test &= ~word;
            } while ((test & CARRY_MASK) == 0);

            d += 4;
        }
    }

    if ((*d = *s) == '\0') {
        return dst;
    }

    while ((*++d = *++s) != '\0') {
        ;
    }

    return dst;
}

char* strncpy(char* dst, const char* src, size_t n) {
    const u8* s = (const u8*)src - 1;
    u8* d = (u8*)dst - 1;

    n++;

    while (--n) {
        if ((*++d = *++s) == '\0') {
            while (--n) {
                *++d = '\0';
            }

            break;
        }
    }

    return dst;
}

char* strcat(char* dst, const char* src) {
    const u8* s = (const u8*)src - 1;
    u8* d = (u8*)dst - 1;

    while (*++d) {
        ;
    }

    d--;

    while ((*++d = *++s)) {
        ;
    }

    return dst;
}

char* strncat(char* dst, const char* src, size_t n) {
    const u8* s = (const u8*)src - 1;
    u8* d = (u8*)dst - 1;

    while (*++d) {
        ;
    }

    d--;
    n++;

    while (--n) {
        if ((*++d = *++s) == '\0') {
            d--;
            break;
        }
    }

    *++d = '\0';
    return dst;
}

int strcmp(const char* s1, const char* s2) {
    u8* p1 = (u8*)s1;
    u8* p2 = (u8*)s2;
    u32 c1;
    u32 c2;
    u32 align;
    u32 w1;
    u32 w2;
    u32 test;

    c1 = *p1;
    c2 = *p2;

    if (c1 - c2) {
        return c1 - c2;
    }

    if ((align = (u32)p1 & 3) == ((u32)p2 & 3)) {
        if (align != 0) {
            if (c1 == '\0') {
                return 0;
            }

            for (align = 3 - align; align != 0; align--) {
                c1 = *++p1;
                c2 = *++p2;

                if (c1 - c2) {
                    return c1 - c2;
                }

                if (c1 == '\0') {
                    return 0;
                }
            }

            p1++;
            p2++;
        }

        w1 = *(u32*)p1;
        w2 = *(u32*)p2;
        test = w1 + ONES_MASK;
        test &= ~w1;

        if ((test & CARRY_MASK) == 0) {
            while (w1 == w2) {
                w1 = *++((u32*)p1);
                w2 = *++((u32*)p2);
                test = w1 + ONES_MASK;

                if (test & CARRY_MASK) {
                    break;
                }
            }
        }

        c1 = *p1;
        c2 = *p2;

        if (c1 - c2) {
            return c1 - c2;
        }
    }

    if (c1 == '\0') {
        return 0;
    }

    for (;;) {
        c1 = *++p1;
        c2 = *++p2;

        if (c1 - c2) {
            return c1 - c2;
        }

        if (c1 == '\0') {
            return 0;
        }
    }
}

int strncmp(const char* s1, const char* s2, size_t n) {
    const u8* p1 = (const u8*)s1 - 1;
    const u8* p2 = (const u8*)s2 - 1;
    u32 c1;
    u32 c2;

    n++;

    while (--n) {
        if ((c1 = *++p1) != (c2 = *++p2)) {
            return c1 - c2;
        }

        if (c1 == '\0') {
            break;
        }
    }

    return 0;
}

char* strchr(const char* s, int c) {
    const u8* p = (const u8*)s - 1;
    u32 target = (u8)c;
    u32 ch;

    while ((ch = *++p) != 0) {
        if (ch == target) {
            return (char*)p;
        }
    }

    return target ? NULL : (char*)p;
}

char* strstr(const char* s, const char* pattern) {
    const u8* p = (const u8*)s - 1;
    const u8* pat = (const u8*)pattern - 1;
    u32 first;
    u32 ca;
    u32 cb;

    if (pattern == NULL || (first = *++pat) == '\0') {
        return (char*)s;
    }

    while ((ca = *++p) != '\0') {
        if (ca == first) {
            const u8* a = p - 1;
            const u8* b = pat - 1;

            while ((ca = *++a) == (cb = *++b) && ca != '\0') {
                ;
            }

            if (cb == '\0') {
                return (char*)p;
            }
        }
    }

    return NULL;
}
