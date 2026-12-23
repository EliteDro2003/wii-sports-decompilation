#include <ctype.h>
#include <string.h>

#include <internal/mbstring.h>

int mbtowc(wchar_t* dst, const char* src, size_t n) {
    return (&_current_locale)->cmap->mbtowc(dst, src, n);
}

int __mbtowc_noconv(wchar_t* dst, const char* src, size_t n) {
    if (src == NULL) {
        return 0;
    }

    if (n == 0) {
        return -1;
    }

    if (dst != NULL) {
        *dst = *(const u8*)src;
    }

    if (*src == '\0') {
        return 0;
    }

    return 1;
}

int __wctomb_noconv(char* dst, wchar_t c) {
    if (dst == NULL) {
        return 0;
    }

    *dst = c;
    return 1;
}

size_t mbstowcs(wchar_t* dst, const char* src, size_t n) {
    size_t i;
    int len;
    size_t left = strlen(src);

    if (dst != NULL) {
        for (i = 0; i < n; i++) {
            if (*src != '\0') {
                len = mbtowc(dst++, src, left);

                if (len > 0) {
                    src += len;
                    left -= len;
                } else {
                    return -1;
                }
            } else {
                *dst = L'\0';
                break;
            }
        }
    } else {
        i = 0;
    }

    return i;
}

size_t wcstombs(char* dst, const wchar_t* src, size_t n) {
    char buf[16];
    int len;
    size_t total = 0;
    const wchar_t* p;

    if (dst == NULL || src == NULL) {
        return 0;
    }

    p = src;

    while (total <= n) {
        if (*p == L'\0') {
            dst[total] = '\0';
            break;
        }

        len = (&_current_locale)->cmap->wctomb(buf, *p++);

        if (total + len > n) {
            break;
        }

        strncpy(dst + total, buf, len);
        total += len;
    }

    return total;
}
