#include <internal/wstring.h>

size_t wcslen(const wchar_t* s) {
    const wchar_t* p = s - 1;
    size_t len = -1;

    do {
        len++;
    } while (*++p);

    return len;
}

wchar_t* wcscpy(wchar_t* dst, const wchar_t* src) {
    const wchar_t* s = src - 1;
    wchar_t* d = dst - 1;

    while ((*++d = *++s)) {
        ;
    }

    return dst;
}

wchar_t* wcsncpy(wchar_t* dst, const wchar_t* src, size_t n) {
    const wchar_t* s = src - 1;
    wchar_t* d = dst - 1;

    n++;

    while (--n) {
        if ((*++d = *++s) == L'\0') {
            while (--n) {
                *++d = L'\0';
            }

            break;
        }
    }

    return dst;
}

wchar_t* wcscat(wchar_t* dst, const wchar_t* src) {
    const wchar_t* s = src - 1;
    wchar_t* d = dst - 1;

    while (*++d) {
        ;
    }

    d--;

    while ((*++d = *++s)) {
        ;
    }

    return dst;
}

int wcscmp(const wchar_t* s1, const wchar_t* s2) {
    const wchar_t* p1 = s1 - 1;
    const wchar_t* p2 = s2 - 1;
    wchar_t c1;
    wchar_t c2;

    while ((c1 = *++p1) == (c2 = *++p2)) {
        if (c1 == L'\0') {
            return 0;
        }
    }

    return c1 - c2;
}

wchar_t* wcschr(const wchar_t* s, wchar_t c) {
    const wchar_t* p = s - 1;
    u32 target = c;
    u32 ch;

    while ((ch = *++p) != 0) {
        if (ch == target) {
            return (wchar_t*)p;
        }
    }

    return target ? NULL : (wchar_t*)p;
}
