#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include <internal/mbstring.h>
#include <internal/scanf.h>
#include <internal/strtold.h>
#include <internal/strtoul.h>

// Names in this file are guesses, except for the functions with symbols

#define BAD_CONVERSION 0xFF

typedef enum {
    SIZE_NORMAL,
    SIZE_CHAR,
    SIZE_SHORT,
    SIZE_LONG,
    SIZE_INTMAX,
    SIZE_SIZE_T,
    SIZE_PTRDIFF,
    SIZE_LONG_LONG,
    SIZE_DOUBLE,
    SIZE_LONG_DOUBLE,
    SIZE_WCHAR,
} ArgSize;

typedef struct ScanFormat {
    u8 suppress;     // at 0x0
    u8 has_width;    // at 0x1
    u8 size;         // at 0x2
    u8 conversion;   // at 0x3
    int width;       // at 0x4
    u8 char_set[32]; // at 0x8
} ScanFormat;

#define SET_ADD(set, c) (set)[(u8)(c) >> 3] |= 1 << ((c) & 7)
#define SET_HAS(set, c) ((set)[(u8)(c) >> 3] & (1 << ((c) & 7)))

#define GET_CHAR() (*read)(arg, 0, __GetChar)
#define UNGET_CHAR(c) (*read)(arg, c, __UngetChar)
#define TEST_ERROR() (*read)(arg, 0, __TestForError)

static const char* parse_format(const char* format, ScanFormat* out) {
    const char* s = format;
    int c;
    int hasSize = TRUE;
    int invert;
    int last;
    int i;
    u8* set;
    ScanFormat f = {FALSE, FALSE, SIZE_NORMAL, 0, INT_MAX, {0}};

    c = *++s;

    if (c == '%') {
        f.conversion = c;
        *out = f;
        return s + 1;
    }

    if (c == '*') {
        f.suppress = TRUE;
        c = *++s;
    }

    if (isdigit(c)) {
        f.width = 0;

        do {
            f.width = f.width * 10 + (c - '0');
            c = *++s;
        } while (isdigit(c));

        if (f.width == 0) {
            f.conversion = BAD_CONVERSION;
            *out = f;
            return s + 1;
        }

        f.has_width = TRUE;
    }

    hasSize = TRUE;

    switch (c) {
    case 'h': {
        f.size = SIZE_SHORT;

        if (s[1] == 'h') {
            f.size = SIZE_CHAR;
            c = *++s;
        }
        break;
    }

    case 'l': {
        f.size = SIZE_LONG;

        if (s[1] == 'l') {
            f.size = SIZE_LONG_LONG;
            c = *++s;
        }
        break;
    }

    case 'L': {
        f.size = SIZE_LONG_DOUBLE;
        break;
    }

    case 'j': {
        f.size = SIZE_INTMAX;
        break;
    }

    case 'z': {
        f.size = SIZE_SIZE_T;
        break;
    }

    case 't': {
        f.size = SIZE_PTRDIFF;
        break;
    }

    default: {
        hasSize = FALSE;
        break;
    }
    }

    if (hasSize) {
        c = *++s;
    }

    f.conversion = c;

    switch (c) {
    case 'd':
    case 'i':
    case 'o':
    case 'u':
    case 'x':
    case 'X': {
        if (f.size == SIZE_LONG_DOUBLE) {
            f.conversion = BAD_CONVERSION;
        }
        break;
    }

    case 'a':
    case 'e':
    case 'f':
    case 'g':
    case 'A':
    case 'E':
    case 'F':
    case 'G': {
        if (f.size == SIZE_CHAR || f.size == SIZE_SHORT ||
            f.size == SIZE_INTMAX || f.size == SIZE_SIZE_T ||
            f.size == SIZE_PTRDIFF || f.size == SIZE_LONG_LONG) {
            f.conversion = BAD_CONVERSION;
        } else if (f.size == SIZE_LONG) {
            f.size = SIZE_DOUBLE;
        }
        break;
    }

    case 'p': {
        f.size = SIZE_LONG;
        f.conversion = 'x';
        break;
    }

    case 'c': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.size != SIZE_NORMAL) {
            f.conversion = BAD_CONVERSION;
        }
        break;
    }

    case 's': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.size != SIZE_NORMAL) {
            f.conversion = BAD_CONVERSION;
        }

        for (i = 32, set = f.char_set; i != 0; i--) {
            *set++ = 0xFF;
        }

        // Every character except the white space
        f.char_set[1] = 0xC1;
        f.char_set[4] = 0xFE;
        break;
    }

    case 'n': {
        break;
    }

    case '[': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.size != SIZE_NORMAL) {
            f.conversion = BAD_CONVERSION;
        }

        c = *++s;
        invert = FALSE;

        if (c == '^') {
            invert = TRUE;
            c = *++s;
        }

        if (c == ']') {
            SET_ADD(f.char_set, ']');
            c = *++s;
        }

        while (c != '\0' && c != ']') {
            SET_ADD(f.char_set, c);

            if (s[1] == '-' && (last = s[2]) != '\0' && last != ']') {
                while (++c <= last) {
                    SET_ADD(f.char_set, c);
                }

                s += 3;
                c = *s;
            } else {
                c = *++s;
            }
        }

        if (c == '\0') {
            f.conversion = BAD_CONVERSION;
            break;
        }

        if (invert) {
            set = f.char_set;

            for (i = 32; i != 0; i--, set++) {
                *set = ~*set;
            }
        }
        break;
    }

    default: {
        f.conversion = BAD_CONVERSION;
        break;
    }
    }

    *out = f;
    return s + 1;
}

int __sformatter(__ReadProc read, void* arg, const char* format, va_list args,
                 BOOL secure) {
    char c;
    int numRead;
    int numAssigned;
    int numConverted;
    int received;
    const char* s = format;
    long value;
    u32 uvalue;
    int length;
    char* dst;
    s64 llvalue = 0;
    u64 ullvalue;
    char* start;
    int base;
    BOOL negative;
    BOOL overflow;
    long double real;
    char ch;
    BOOL fits;
    u32 maxLength;
    BOOL failed;
    ScanFormat f;

    failed = FALSE;
    numRead = 0;
    numAssigned = 0;
    numConverted = 0;

    while ((c = *s) != '\0') {
        if (isspace(c)) {
            do {
                c = *++s;
            } while (isspace(c));

            if (!failed) {
                while (isspace(ch = GET_CHAR())) {
                    numRead++;
                }

                UNGET_CHAR(ch);
            }
            continue;
        }

        if (c != '%' && !failed) {
            if ((ch = GET_CHAR()) != (u8)c) {
                UNGET_CHAR(ch);

                if (!secure) {
                    goto exit;
                }

                failed = TRUE;
                s++;
                continue;
            }

            numRead++;
            s++;
            continue;
        }

        s = parse_format(s, &f);

        if (!f.suppress && f.conversion != '%') {
            dst = va_arg(args, char*);
        } else {
            dst = NULL;
        }

        if (f.conversion != 'n' && !failed && TEST_ERROR()) {
            if (!secure) {
                goto exit;
            }

            failed = TRUE;
        }

        switch (f.conversion) {
        case 'd': {
            base = 10;
            goto read_signed;
        }

        case 'i': {
            base = 0;
        }

        read_signed: {
            if (failed) {
                value = 0;
                llvalue = 0;
            } else {
                if (f.size == SIZE_LONG_LONG || f.size == SIZE_INTMAX) {
                    ullvalue = __strtoull(base, f.width, read, arg, &length,
                                          &negative, &overflow);
                } else {
                    uvalue = __strtoul(base, f.width, read, arg, &length,
                                       &negative, &overflow);
                }

                if (length == 0) {
                    if (!secure) {
                        goto exit;
                    }

                    failed = TRUE;
                    value = 0;
                    llvalue = 0;
                } else {
                    numRead += length;

                    if (f.size == SIZE_LONG_LONG || f.size == SIZE_INTMAX) {
                        if (negative) {
                            llvalue = -ullvalue;
                        } else {
                            llvalue = ullvalue;
                        }
                    } else {
                        value = negative ? -uvalue : uvalue;
                    }
                }
            }

            if (dst != NULL) {
                switch (f.size) {
                case SIZE_NORMAL: {
                    *(int*)dst = value;
                    break;
                }

                case SIZE_CHAR: {
                    *(char*)dst = value;
                    break;
                }

                case SIZE_SHORT: {
                    *(short*)dst = value;
                    break;
                }

                case SIZE_LONG: {
                    *(long*)dst = value;
                    break;
                }

                case SIZE_INTMAX: {
                    *(s64*)dst = llvalue;
                    break;
                }

                case SIZE_SIZE_T: {
                    *(size_t*)dst = value;
                    break;
                }

                case SIZE_PTRDIFF: {
                    *(int*)dst = value;
                    break;
                }

                case SIZE_LONG_LONG: {
                    *(s64*)dst = llvalue;
                    break;
                }
                }

                if (!failed) {
                    numAssigned++;
                }
            }

            numConverted++;
            break;
        }

        case 'o': {
            base = 8;
            goto read_unsigned;
        }

        case 'u': {
            base = 10;
            goto read_unsigned;
        }

        case 'x':
        case 'X': {
            base = 16;
        }

        read_unsigned: {
            if (failed) {
                uvalue = 0;
                ullvalue = 0;
            } else {
                if (f.size == SIZE_LONG_LONG || f.size == SIZE_INTMAX) {
                    ullvalue = __strtoull(base, f.width, read, arg, &length,
                                          &negative, &overflow);
                } else {
                    uvalue = __strtoul(base, f.width, read, arg, &length,
                                       &negative, &overflow);
                }

                if (length == 0) {
                    if (!secure) {
                        goto exit;
                    }

                    failed = TRUE;
                    uvalue = 0;
                    ullvalue = 0;
                } else {
                    numRead += length;

                    // Not matching: the original loads the size again for the
                    // second test. Nested, joined, switch and conditional
                    // forms, inline helpers, casts and loops were tried. Only
                    // a volatile read of the size gives the same code.
                    if (negative) {
                        if (f.size == SIZE_LONG_LONG) {
                            ullvalue = -ullvalue;
                        }

                        if (f.size != SIZE_LONG_LONG) {
                            uvalue = -uvalue;
                        }
                    }
                }
            }

            if (dst != NULL) {
                switch (f.size) {
                case SIZE_NORMAL: {
                    *(u32*)dst = uvalue;
                    break;
                }

                case SIZE_CHAR: {
                    *(u8*)dst = uvalue;
                    break;
                }

                case SIZE_SHORT: {
                    *(u16*)dst = uvalue;
                    break;
                }

                case SIZE_LONG: {
                    *(unsigned long*)dst = uvalue;
                    break;
                }

                case SIZE_INTMAX: {
                    *(u64*)dst = ullvalue;
                    break;
                }

                case SIZE_SIZE_T: {
                    *(size_t*)dst = uvalue;
                    break;
                }

                case SIZE_PTRDIFF: {
                    *(int*)dst = uvalue;
                    break;
                }

                case SIZE_LONG_LONG: {
                    *(u64*)dst = ullvalue;
                    break;
                }
                }

                if (!failed) {
                    numAssigned++;
                }
            }

            numConverted++;
            break;
        }

        case 'a':
        case 'e':
        case 'f':
        case 'g':
        case 'A':
        case 'E':
        case 'F':
        case 'G': {
            if (failed) {
                real = NAN;
            } else {
                real = __strtold(f.width, read, arg, &length, &overflow);

                if (length == 0) {
                    if (!secure) {
                        goto exit;
                    }

                    failed = TRUE;
                    real = NAN;
                } else {
                    numRead += length;
                }
            }

            if (dst != NULL) {
                switch (f.size) {
                case SIZE_NORMAL: {
                    *(float*)dst = real;
                    break;
                }

                case SIZE_DOUBLE: {
                    *(double*)dst = real;
                    break;
                }

                case SIZE_LONG_DOUBLE: {
                    *(long double*)dst = real;
                    break;
                }
                }

                if (!failed) {
                    numAssigned++;
                }
            }

            numConverted++;
            break;
        }

        case 'c': {
            if (!f.has_width) {
                f.width = 1;
            }

            if (dst != NULL) {
                if (secure) {
                    fits = TRUE;
                    maxLength = va_arg(args, u32);
                }

                length = 0;

                if (failed) {
                    if (maxLength != 0) {
                        *dst = '\0';
                    }
                    break;
                }

                start = dst;

                while (f.width-- != 0 &&
                       (!secure || (fits = maxLength > length)) &&
                       (received = GET_CHAR()) != EOF) {
                    ch = received;

                    if (f.size == SIZE_WCHAR) {
                        mbtowc((wchar_t*)dst, &ch, 1);
                        dst++; // Only half of a wchar_t
                    } else {
                        *dst++ = ch;
                    }

                    length++;
                }

                ch = received;

                if (length == 0 || (secure && !fits)) {
                    if (!secure) {
                        goto exit;
                    }

                    failed = TRUE;

                    if (maxLength != 0) {
                        *start = '\0';
                    }
                    break;
                }

                numRead += length;
                numAssigned++;
            } else {
                length = 0;

                while (f.width-- != 0 && (received = GET_CHAR()) != EOF) {
                    ch = received;
                    length++;
                }

                ch = received;

                if (length == 0) {
                    goto exit;
                }
            }

            numConverted++;
            break;
        }

        case '%': {
            if (failed) {
                break;
            }

            while (isspace(ch = GET_CHAR())) {
                numRead++;
            }

            if (ch != '%') {
                UNGET_CHAR(ch);

                if (!secure) {
                    goto exit;
                }

                failed = TRUE;
            } else {
                numRead++;
            }
            break;
        }

        case 's': {
            if (!failed) {
                ch = GET_CHAR();

                while (isspace(ch)) {
                    numRead++;
                    ch = GET_CHAR();
                }

                UNGET_CHAR(ch);
            }
            // fall through
        }

        case '[': {
            if (dst != NULL) {
                char* start;

                if (secure) {
                    fits = TRUE;
                    maxLength = va_arg(args, u32) - 1;
                }

                length = 0;

                if (failed) {
                    if (maxLength != 0) {
                        *dst = '\0';
                    }
                    break;
                }

                start = dst;

                while (f.width-- != 0 &&
                       (!secure || (fits = maxLength >= length)) &&
                       (received = GET_CHAR()) != EOF) {
                    ch = received;

                    if (!SET_HAS(f.char_set, ch)) {
                        break;
                    }

                    if (f.size == SIZE_WCHAR) {
                        mbtowc((wchar_t*)dst, &ch, 1);
                        dst += sizeof(wchar_t);
                    } else {
                        *dst++ = ch;
                    }

                    length++;
                }

                ch = received;

                if (length == 0 || (secure && !fits)) {
                    UNGET_CHAR(ch);

                    if (!secure) {
                        goto exit;
                    }

                    failed = TRUE;

                    if (maxLength != 0) {
                        *start = '\0';
                    }
                    break;
                }

                numRead += length;

                if (f.size == SIZE_WCHAR) {
                    *(wchar_t*)dst = L'\0';
                } else {
                    *dst = '\0';
                }

                numAssigned++;
            } else {
                length = 0;

                while (f.width-- != 0 && (received = GET_CHAR()) != EOF) {
                    ch = received;

                    if (!SET_HAS(f.char_set, ch)) {
                        break;
                    }

                    length++;
                }

                ch = received;

                if (length == 0) {
                    UNGET_CHAR(ch);
                    break;
                }

                numRead += length;
            }

            if (f.width >= 0) {
                UNGET_CHAR(ch);
            }

            numConverted++;
            break;
        }

        case 'n': {
            if (dst != NULL) {
                switch (f.size) {
                case SIZE_NORMAL: {
                    *(int*)dst = numRead;
                    break;
                }

                case SIZE_SHORT: {
                    *(short*)dst = numRead;
                    break;
                }

                case SIZE_LONG: {
                    *(long*)dst = numRead;
                    break;
                }

                case SIZE_CHAR: {
                    *(char*)dst = numRead;
                    break;
                }

                case SIZE_LONG_LONG: {
                    *(s64*)dst = numRead;
                    break;
                }
                }
            }
            break;
        }

        case BAD_CONVERSION:
        default: {
            goto exit;
        }
        }
    }

exit:
    if (TEST_ERROR() && numConverted == 0) {
        return EOF;
    }

    return numAssigned;
}

int __StringRead(void* arg, int c, int action) {
    __InStr* in = (__InStr*)arg;

    switch (action) {
    case __GetChar: {
        if (*in->next == '\0') {
            in->at_end = TRUE;
            return EOF;
        }

        c = (u8)*in->next;
        in->next++;
        return c;
    }

    case __UngetChar: {
        if (!in->at_end) {
            in->next--;
        } else {
            in->at_end = FALSE;
        }

        return c;
    }

    case __TestForError: {
        return in->at_end;
    }
    }

    return 0;
}

int sscanf(const char* str, const char* format, ...) {
    va_list args;
    __InStr in;

    va_start(args, format);

    in.next = str;

    if (str == NULL || *str == '\0') {
        return EOF;
    }

    in.at_end = FALSE;
    return __sformatter(__StringRead, &in, format, args, FALSE);
}
