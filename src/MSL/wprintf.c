#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <internal/ansi_fp.h>
#include <internal/mbstring.h>
#include <internal/wmem.h>

// The wide twin of printf.c. The differences between the two are in the
// original.
//
// Names in this file are guesses, except for the functions with symbols

#define BUFFER_SIZE 512

// The longest text of one number
#define MAX_LENGTH 509

// The number of digits asked from __num2dec()
#define MAX_DIGITS 32

#define BAD_CONVERSION 0xFFFF

typedef enum { JUSTIFY_LEFT, JUSTIFY_RIGHT, JUSTIFY_ZERO } Justify;

typedef enum { SIGN_MINUS, SIGN_PLUS, SIGN_SPACE } Sign;

typedef enum {
    SIZE_NORMAL,
    SIZE_CHAR,
    SIZE_SHORT,
    SIZE_LONG,
    SIZE_LONG_LONG,
    SIZE_WCHAR,
    SIZE_INTMAX,
    SIZE_SIZE_T,
    SIZE_PTRDIFF,
    SIZE_LONG_DOUBLE,
} ArgSize;

typedef struct PrintFormat {
    u8 justify;         // at 0x0
    u8 sign;            // at 0x1
    u8 has_precision;   // at 0x2
    u8 alternate;       // at 0x3
    u8 size;            // at 0x4
    wchar_t conversion; // at 0x6
    int width;          // at 0x8
    int precision;      // at 0xC
} PrintFormat;

static const wchar_t* parse_format(const wchar_t* format, va_list args,
                                PrintFormat* out) {
    const wchar_t* s = format;
    wchar_t c;
    BOOL found;
    PrintFormat f;

    f.justify = JUSTIFY_RIGHT;
    f.sign = SIGN_MINUS;
    f.has_precision = FALSE;
    f.alternate = FALSE;
    f.size = SIZE_NORMAL;
    f.width = 0;
    f.precision = 0;

    c = *++s;

    if (c == L'%') {
        f.conversion = c;
        *out = f;
        return s + 1;
    }

    for (;;) {
        found = TRUE;

        switch (c) {
        case L'-': {
            f.justify = JUSTIFY_LEFT;
            break;
        }

        case L'+': {
            f.sign = SIGN_PLUS;
            break;
        }

        case L' ': {
            if (f.sign != SIGN_PLUS) {
                f.sign = SIGN_SPACE;
            }
            break;
        }

        case L'#': {
            f.alternate = TRUE;
            break;
        }

        case L'0': {
            if (f.justify != JUSTIFY_LEFT) {
                f.justify = JUSTIFY_ZERO;
            }
            break;
        }

        default: {
            found = FALSE;
            break;
        }
        }

        if (!found) {
            break;
        }

        c = *++s;
    }

    if (c == L'*') {
        f.width = va_arg(args, int);

        if (f.width < 0) {
            f.justify = JUSTIFY_LEFT;
            f.width = -f.width;
        }

        c = *++s;
    } else {
        while (iswdigit(c)) {
            f.width = f.width * 10 + (c - L'0');
            c = *++s;
        }
    }

    if (f.width > MAX_LENGTH) {
        f.conversion = BAD_CONVERSION;
        *out = f;
        return s + 1;
    }

    if (c == L'.') {
        f.has_precision = TRUE;
        c = *++s;

        if (c == L'*') {
            f.precision = va_arg(args, int);

            if (f.precision < 0) {
                f.has_precision = FALSE;
            }

            c = *++s;
        } else {
            while (iswdigit(c)) {
                f.precision = f.precision * 10 + (c - L'0');
                c = *++s;
            }
        }
    }

    found = TRUE;

    switch (c) {
    case L'h': {
        f.size = SIZE_SHORT;

        if (s[1] == L'h') {
            f.size = SIZE_CHAR;
            c = *++s;
        }
        break;
    }

    case L'l': {
        f.size = SIZE_LONG;

        if (s[1] == L'l') {
            f.size = SIZE_LONG_LONG;
            c = *++s;
        }
        break;
    }

    case L'L': {
        f.size = SIZE_LONG_DOUBLE;
        break;
    }

    case L'j': {
        f.size = SIZE_INTMAX;
        break;
    }

    case L't': {
        f.size = SIZE_PTRDIFF;
        break;
    }

    case L'z': {
        f.size = SIZE_SIZE_T;
        break;
    }

    default: {
        found = FALSE;
        break;
    }
    }

    if (found) {
        c = *++s;
    }

    f.conversion = c;

    switch (c) {
    case L'd':
    case L'i':
    case L'u':
    case L'o':
    case L'x':
    case L'X': {
        if (f.size == SIZE_LONG_DOUBLE) {
            f.size = SIZE_LONG_LONG;
        }

        if (!f.has_precision) {
            f.precision = 1;
        } else if (f.justify == JUSTIFY_ZERO) {
            f.justify = JUSTIFY_RIGHT;
        }
        break;
    }

    case L'f':
    case L'F': {
        if (f.size == SIZE_SHORT || f.size == SIZE_INTMAX ||
            f.size == SIZE_SIZE_T || f.size == SIZE_PTRDIFF ||
            f.size == SIZE_LONG_LONG) {
            f.conversion = BAD_CONVERSION;
            break;
        }

        if (!f.has_precision) {
            f.precision = 6;
        }
        break;
    }

    case L'a':
    case L'A': {
        if (!f.has_precision) {
            f.precision = 13;
        }

        if (f.size == SIZE_SHORT || f.size == SIZE_INTMAX ||
            f.size == SIZE_SIZE_T || f.size == SIZE_PTRDIFF ||
            f.size == SIZE_LONG_LONG || f.size == SIZE_CHAR) {
            f.conversion = BAD_CONVERSION;
            break;
        }
        break;
    }

    case L'g':
    case L'G': {
        if (f.precision == 0) {
            f.precision = 1;
        }
        // fall through
    }

    case L'e':
    case L'E': {
        if (f.size == SIZE_SHORT || f.size == SIZE_INTMAX ||
            f.size == SIZE_SIZE_T || f.size == SIZE_PTRDIFF ||
            f.size == SIZE_LONG_LONG || f.size == SIZE_CHAR) {
            f.conversion = BAD_CONVERSION;
            break;
        }

        if (!f.has_precision) {
            f.precision = 6;
        }
        break;
    }

    case L'p': {
        f.size = SIZE_LONG;
        f.alternate = TRUE;
        f.conversion = L'x';
        f.precision = 8;
        break;
    }

    case L'c': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.has_precision || f.size != SIZE_NORMAL) {
            f.conversion = BAD_CONVERSION;
        }
        break;
    }

    case L's': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.size != SIZE_NORMAL) {
            f.conversion = BAD_CONVERSION;
        }
        break;
    }

    case L'n': {
        if (f.size == SIZE_LONG_DOUBLE) {
            f.size = SIZE_LONG_LONG;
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

static wchar_t* long2str(long num, wchar_t* buffer, PrintFormat f) {
    u32 value = num;
    u32 base;
    wchar_t* p;
    int numDigits;
    int digit;
    BOOL negative = FALSE;

    p = buffer;
    *--p = L'\0';
    numDigits = 0;

    if (num == 0 && f.precision == 0 && !(f.alternate && f.conversion == L'o')) {
        return p;
    }

    switch (f.conversion) {
    case L'd':
    case L'i': {
        base = 10;

        if (num < 0) {
            if (value != 0x80000000) {
                value = -value;
            }

            negative = TRUE;
        }
        break;
    }

    case L'o': {
        base = 8;
        f.sign = SIGN_MINUS;
        break;
    }

    case L'u': {
        base = 10;
        f.sign = SIGN_MINUS;
        break;
    }

    case L'x':
    case L'X': {
        base = 16;
        f.sign = SIGN_MINUS;
        break;
    }
    }

    do {
        digit = value % base;
        value /= base;

        if (digit < 10) {
            digit += L'0';
        } else {
            digit -= 10;

            if (f.conversion == L'x') {
                digit += L'a';
            } else {
                digit += L'A';
            }
        }

        *--p = digit;
        numDigits++;
    } while (value != 0);

    if (base == 8 && f.alternate && *p != L'0') {
        *--p = L'0';
        numDigits++;
    }

    if (f.justify == JUSTIFY_ZERO) {
        f.precision = f.width;

        if (negative || f.sign) {
            f.precision--;
        }

        if (base == 16 && f.alternate) {
            f.precision -= 2;
        }
    }

    if (buffer - p + f.precision > MAX_LENGTH) {
        return NULL;
    }

    while (numDigits < f.precision) {
        *--p = L'0';
        numDigits++;
    }

    if (base == 16 && f.alternate) {
        *--p = f.conversion;
        *--p = L'0';
    }

    if (negative) {
        *--p = L'-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = L'+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = L' ';
    }

    return p;
}

static wchar_t* longlong2str(s64 num, wchar_t* buffer, PrintFormat f) {
    u64 value = num;
    u64 base;
    wchar_t* p;
    int numDigits;
    int digit;
    BOOL negative = FALSE;

    p = buffer;
    *--p = L'\0';
    numDigits = 0;

    if (num == 0 && f.precision == 0 && !(f.alternate && f.conversion == L'o')) {
        return p;
    }

    switch (f.conversion) {
    case L'd':
    case L'i': {
        base = 10;

        if (num < 0) {
            if (value != 0x8000000000000000) {
                value = -value;
            }

            negative = TRUE;
        }
        break;
    }

    case L'o': {
        base = 8;
        f.sign = SIGN_MINUS;
        break;
    }

    case L'u': {
        base = 10;
        f.sign = SIGN_MINUS;
        break;
    }

    case L'x':
    case L'X': {
        base = 16;
        f.sign = SIGN_MINUS;
        break;
    }
    }

    do {
        digit = value % base;
        value /= base;

        if (digit < 10) {
            digit += L'0';
        } else {
            digit -= 10;

            if (f.conversion == L'x') {
                digit += L'a';
            } else {
                digit += L'A';
            }
        }

        *--p = digit;
        numDigits++;
    } while (value != 0);

    if (base == 8 && f.alternate && *p != L'0') {
        *--p = L'0';
        numDigits++;
    }

    if (f.justify == JUSTIFY_ZERO) {
        f.precision = f.width;

        if (negative || f.sign) {
            f.precision--;
        }

        if (base == 16 && f.alternate) {
            f.precision -= 2;
        }
    }

    if (buffer - p + f.precision > MAX_LENGTH) {
        return NULL;
    }

    while (numDigits < f.precision) {
        *--p = L'0';
        numDigits++;
    }

    if (base == 16 && f.alternate) {
        *--p = f.conversion;
        *--p = L'0';
    }

    if (negative) {
        *--p = L'-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = L'+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = L' ';
    }

    return p;
}

static wchar_t* double2hex(long double num, wchar_t* buffer, PrintFormat f) {
    PrintFormat expFormat;
    decform form;
    decimal d;
    wchar_t point = (u8)*__lconv.decimal_point;
    wchar_t* p;
    u8* bytes;
    int exponent;
    int bit;
    int i;
    u8 digit;
    long double magnitude;

    if (f.precision > MAX_LENGTH) {
        return NULL;
    }

    form.style = 0;
    form.digits = MAX_DIGITS;
    __num2dec(&form, num, &d);

    magnitude = fabs(num);

    if (magnitude == 0.0) {
        p = buffer - 6;
        wcscpy(p, L"0x0p0");
        return p;
    }

    if (d.sig.text[0] == 'I') {
        if (d.sgn) {
            p = buffer - 5;

            if (f.conversion == L'A') {
                wcscpy(p, L"-INF");
            } else {
                wcscpy(p, L"-inf");
            }
        } else {
            p = buffer - 4;

            if (f.conversion == L'A') {
                wcscpy(p, L"INF");
            } else {
                wcscpy(p, L"inf");
            }
        }

        return p;
    }

    if (d.sig.text[0] == 'N') {
        if (d.sgn) {
            p = buffer - 5;

            if (f.conversion == L'A') {
                wcscpy(p, L"-NAN");
            } else {
                wcscpy(p, L"-nan");
            }
        } else {
            p = buffer - 4;

            if (f.conversion == L'A') {
                wcscpy(p, L"NAN");
            } else {
                wcscpy(p, L"nan");
            }
        }

        return p;
    }

    expFormat.justify = JUSTIFY_RIGHT;
    expFormat.sign = SIGN_PLUS;
    expFormat.has_precision = FALSE;
    expFormat.alternate = FALSE;
    expFormat.size = SIZE_NORMAL;
    expFormat.conversion = L'd';
    expFormat.width = 0;
    expFormat.precision = 1;

    exponent = (((u32)((u8*)&num)[0] << 25) | ((u32)((u8*)&num)[1] << 17)) >> 21;
    exponent -= 1023;

    p = long2str(exponent, buffer, expFormat);

    if (f.conversion == L'a') {
        *--p = L'p';
    } else {
        *--p = L'P';
    }

    bytes = (u8*)&num;

    // The last bit of the last digit
    bit = f.precision * 4 + 11;

    for (i = f.precision; i >= 1; i--, bit -= 4) {
        if (bit < 64) {
            digit = bytes[bit >> 3] >> (7 - (bit & 7));

            if ((bit & ~7) != ((bit - 4) & ~7)) {
                digit |= (bytes[(bit >> 3) - 1] << 8) >> (7 - (bit & 7));
            }

            digit &= 0xF;

            if (digit < 10) {
                digit += L'0';
            } else if (f.conversion == L'a') {
                digit += L'a' - 10;
            } else {
                digit += L'A' - 10;
            }
        } else {
            digit = L'0';
        }

        *--p = digit;
    }

    if (f.precision != 0 || f.alternate) {
        *--p = point;
    }

    *--p = L'1';

    if (f.conversion == L'a') {
        *--p = L'x';
    } else {
        *--p = L'X';
    }

    *--p = L'0';

    if (d.sgn) {
        *--p = L'-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = L'+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = L' ';
    }

    return p;
}

static void round_decimal(decimal* d, int length) {
    char c;
    char* p;
    char* q;
    int carry;

    if (length < 0) {
    return_zero:
        d->exp = 0;
        d->sig.length = 1;
        d->sig.text[0] = '0';
        return;
    }

    if (length >= d->sig.length) {
        return;
    }

    c = d->sig.text[length] - '0';
    p = (char*)d->sig.text + length;

    if (c == 5) {
        q = (char*)d->sig.text + d->sig.length;

        while (--q > p && *q == '0') {
            ;
        }

        // Exactly one half rounds to even
        carry = q == p ? p[-1] & 1 : 1;
    } else {
        carry = c > 5;
    }

    while (length != 0) {
        c = *--p + carry - '0';

        if ((carry = c > 9) != 0 || c == 0) {
            length--;
        } else {
            *p = c + '0';
            break;
        }
    }

    if (carry != 0) {
        d->exp++;
        d->sig.length = 1;
        d->sig.text[0] = '1';
        return;
    }

    if (length == 0) {
        goto return_zero;
    }

    d->sig.length = length;
}

static wchar_t* float2str(long double num, wchar_t* buffer, PrintFormat f) {
    decimal d;
    decform form;
    char result[BUFFER_SIZE];
    wchar_t* text;
    char* p;
    int exponent;
    int n;
    char* q;
    char* last;
    char sign;
    int numInt;
    int numFrac;
    char point = *__lconv.decimal_point;

    if (f.precision > MAX_LENGTH) {
        return NULL;
    }

    form.style = 0;
    form.digits = MAX_DIGITS;
    __num2dec(&form, num, &d);

    last = (char*)d.sig.text + d.sig.length;

    while (d.sig.length > 1 && *--last == '0') {
        d.sig.length--;
        d.exp++;
    }

    switch (d.sig.text[0]) {
    case '0': {
        d.exp = 0;
        break;
    }

    case 'I': {
        if (num < 0.0) {
            text = buffer - 5;

            if (iswupper(f.conversion)) {
                wcscpy(text, L"-INF");
            } else {
                wcscpy(text, L"-inf");
            }
        } else {
            text = buffer - 4;

            if (iswupper(f.conversion)) {
                wcscpy(text, L"INF");
            } else {
                wcscpy(text, L"inf");
            }
        }

        return text;
    }

    case 'N': {
        if (d.sgn) {
            text = buffer - 5;

            if (iswupper(f.conversion)) {
                wcscpy(text, L"-NAN");
            } else {
                wcscpy(text, L"-nan");
            }
        } else {
            text = buffer - 4;

            if (iswupper(f.conversion)) {
                wcscpy(text, L"NAN");
            } else {
                wcscpy(text, L"nan");
            }
        }

        return text;
    }
    }

    d.exp += d.sig.length - 1;

    p = result + BUFFER_SIZE;
    *--p = '\0';

    switch (f.conversion) {
    case L'g':
    case L'G': {
        if (d.sig.length > f.precision) {
            round_decimal(&d, f.precision);
        }

        if (d.exp < -4 || d.exp >= f.precision) {
            if (f.alternate) {
                f.precision--;
            } else {
                f.precision = d.sig.length - 1;
            }

            if (f.conversion == L'g') {
                f.conversion = L'e';
            } else {
                f.conversion = L'E';
            }

            goto e_format;
        }

        if (f.alternate) {
            f.precision -= d.exp + 1;
        } else {
            f.precision = d.sig.length - (d.exp + 1);

            if (f.precision < 0) {
                f.precision = 0;
            }
        }

        goto f_format;
    }

    case L'e':
    case L'E':
    e_format: {
        if (d.sig.length > f.precision + 1) {
            round_decimal(&d, f.precision + 1);
        }

        exponent = d.exp;
        sign = '+';

        if (exponent < 0) {
            exponent = -exponent;
            sign = '-';
        }

        for (n = 0; exponent != 0 || n < 2; n++) {
            *--p = exponent % 10 + '0';
            exponent /= 10;
        }

        *--p = sign;
        *--p = f.conversion;

        // A bug: this counts from the wrong end of the text
        if (result - p + f.precision > MAX_LENGTH) {
            return NULL;
        }

        if (d.sig.length < f.precision + 1) {
            n = f.precision + 2 - d.sig.length;

            while (--n != 0) {
                *--p = '0';
            }
        }

        n = d.sig.length;
        q = (char*)d.sig.text + d.sig.length;

        while (--n != 0) {
            *--p = *--q;
        }

        if (f.precision != 0 || f.alternate) {
            *--p = point;
        }

        *--p = d.sig.text[0];

        if (d.sgn) {
            *--p = '-';
        } else if (f.sign == SIGN_PLUS) {
            *--p = '+';
        } else if (f.sign == SIGN_SPACE) {
            *--p = ' ';
        }
        break;
    }

    case L'f':
    case L'F':
    f_format: {
        numFrac = -d.exp + d.sig.length - 1;

        if (numFrac < 0) {
            numFrac = 0;
        }

        if (numFrac > f.precision) {
            round_decimal(&d, d.sig.length - (numFrac - f.precision));
            numFrac = -d.exp + d.sig.length - 1;

            if (numFrac < 0) {
                numFrac = 0;
            }
        }

        numInt = d.exp + 1;

        if (numInt < 0) {
            numInt = 0;
        }

        if (numInt + numFrac > MAX_LENGTH) {
            return NULL;
        }

        q = (char*)d.sig.text + d.sig.length;

        for (n = 0; n < f.precision - numFrac; n++) {
            *--p = '0';
        }

        for (n = 0; n < numFrac && n < d.sig.length; n++) {
            *--p = *--q;
        }

        for (; n < numFrac; n++) {
            *--p = '0';
        }

        if (f.precision != 0 || f.alternate) {
            *--p = point;
        }

        if (numInt != 0) {
            for (n = 0; n < numInt - d.sig.length; n++) {
                *--p = '0';
            }

            for (; n < numInt; n++) {
                *--p = *--q;
            }
        } else {
            *--p = '0';
        }

        if (d.sgn) {
            *--p = '-';
        } else if (f.sign == SIGN_PLUS) {
            *--p = '+';
        } else if (f.sign == SIGN_SPACE) {
            *--p = ' ';
        }
        break;
    }
    }

    text = buffer - strlen(p) - 1;
    mbstowcs(text, p, strlen(p));
    return text;
}

int __wpformatter(__wWriteProc write, void* arg, const wchar_t* format,
                 va_list args) {
    int total = 0;
    const wchar_t* s = format;
    const wchar_t* start;
    int width;
    long value;
    s64 llvalue;
    wchar_t* p;
    int length;
    PrintFormat f;
    long double real;
    wchar_t buffer[BUFFER_SIZE];
    wchar_t fill = L' ';

    while (*s != L'\0') {
        start = wcschr(s, L'%');

        if (start == NULL) {
            length = wcslen(s);
            total += length;

            if (length != 0 && (*write)(arg, s, length) == NULL) {
                return -1;
            }
            break;
        }

        length = start - s;
        total += length;

        if (length != 0 && (*write)(arg, s, length) == NULL) {
            return -1;
        }

        s = parse_format(start, args, &f);

        switch (f.conversion) {
        case L'd':
        case L'i': {
            if (f.size == SIZE_LONG) {
                value = va_arg(args, long);
            } else if (f.size == SIZE_LONG_LONG) {
                llvalue = va_arg(args, s64);
            } else if (f.size == SIZE_INTMAX) {
                llvalue = va_arg(args, s64);
            } else if (f.size == SIZE_SIZE_T) {
                value = va_arg(args, size_t);
            } else if (f.size == SIZE_PTRDIFF) {
                value = va_arg(args, long);
            } else {
                value = va_arg(args, int);
            }

            if (f.size == SIZE_SHORT) {
                value = (short)value;
            }

            if (f.size == SIZE_LONG_LONG || f.size == SIZE_INTMAX) {
                p = longlong2str(llvalue, buffer + BUFFER_SIZE, f);

                if (p != NULL) {
                    ;
                } else {
                    goto bad_conversion;
                }
            } else {
                p = long2str(value, buffer + BUFFER_SIZE, f);

                if (p == NULL) {
                    goto bad_conversion;
                }
            }

            length = &buffer[BUFFER_SIZE - 1] - p;
            break;
        }

        case L'o':
        case L'u':
        case L'x':
        case L'X': {
            if (f.size == SIZE_LONG) {
                value = va_arg(args, unsigned long);
            } else if (f.size == SIZE_LONG_LONG) {
                llvalue = va_arg(args, u64);
            } else if (f.size == SIZE_INTMAX) {
                llvalue = va_arg(args, u64);
            } else if (f.size == SIZE_SIZE_T) {
                value = va_arg(args, size_t);
            } else if (f.size == SIZE_PTRDIFF) {
                value = va_arg(args, long);
            } else {
                value = va_arg(args, u32);
            }

            if (f.size == SIZE_SHORT) {
                value = (u16)value;
            }

            if (f.size == SIZE_LONG_LONG || f.size == SIZE_INTMAX) {
                p = longlong2str(llvalue, buffer + BUFFER_SIZE, f);

                if (p != NULL) {
                    ;
                } else {
                    goto bad_conversion;
                }
            } else {
                p = long2str(value, buffer + BUFFER_SIZE, f);

                if (p == NULL) {
                    goto bad_conversion;
                }
            }

            length = &buffer[BUFFER_SIZE - 1] - p;
            break;
        }

        case L'f':
        case L'F':
        case L'e':
        case L'E':
        case L'g':
        case L'G': {
            if (f.size == SIZE_LONG_DOUBLE) {
                real = va_arg(args, long double);
            } else {
                real = va_arg(args, double);
            }

            p = float2str(real, buffer + BUFFER_SIZE, f);

            if (p == NULL) {
                goto bad_conversion;
            }

            length = &buffer[BUFFER_SIZE - 1] - p;
            break;
        }

        case L'a':
        case L'A': {
            if (f.size == SIZE_LONG_DOUBLE) {
                real = va_arg(args, long double);
            } else {
                real = va_arg(args, double);
            }

            p = double2hex(real, buffer + BUFFER_SIZE, f);

            if (p == NULL) {
                goto bad_conversion;
            }

            length = &buffer[BUFFER_SIZE - 1] - p;
            break;
        }

        case L's': {
            if (f.size == SIZE_WCHAR) {
                p = va_arg(args, wchar_t*);

                if (p == NULL) {
                    p = L"";
                }

                if (f.alternate) {
                    // A string that starts with its length
                    length = (u8)*p++;

                    if (f.has_precision && length > f.precision) {
                        length = f.precision;
                    }
                } else if (f.has_precision) {
                    wchar_t* end;

                    length = f.precision;
                    end = (wchar_t*)wmemchr(p, L'\0', length);

                    if (end != NULL) {
                        length = end - p;
                    }
                } else {
                    length = wcslen(p);
                }
            } else {
                int size;
                char* narrow = va_arg(args, char*);

                if (narrow == NULL) {
                    narrow = "";
                }

                if (f.alternate) {
                    // A string that starts with its length
                    // A bug: this reads from p, which isn't set here
                    size = (u8)*p++;

                    if (f.has_precision && size > f.precision) {
                        size = f.precision;
                    }
                } else if (f.has_precision) {
                    char* end;

                    size = f.precision;
                    end = (char*)memchr(narrow, '\0', size);

                    if (end != NULL) {
                        size = end - narrow;
                    }
                } else {
                    size = strlen(narrow);
                }

                length = mbstowcs(buffer, narrow, size);

                if (length < 0) {
                    goto bad_conversion;
                }

                p = buffer;
            }
            break;
        }

        case L'n': {
            p = va_arg(args, wchar_t*);

            switch (f.size) {
            case SIZE_NORMAL: {
                *(int*)p = total;
                break;
            }

            case SIZE_SHORT: {
                *(short*)p = total;
                break;
            }

            case SIZE_LONG: {
                *(long*)p = total;
                break;
            }

            case SIZE_INTMAX: {
                *(s64*)p = total;
                break;
            }

            case SIZE_SIZE_T: {
                *(size_t*)p = total;
                break;
            }

            case SIZE_PTRDIFF: {
                *(int*)p = total;
                break;
            }

            case SIZE_LONG_LONG: {
                *(s64*)p = total;
                break;
            }
            }
            continue;
        }

        case L'c': {
            p = buffer;

            if (f.size == SIZE_WCHAR) {
                *p = va_arg(args, int);
                length = 1;
            } else {
                char c = va_arg(args, int);

                length = mbtowc(p, &c, 1);
            }
            break;
        }

        case L'%': {
            p = buffer;
            *p = L'%';
            length = 1;
            break;
        }

        case BAD_CONVERSION:
        default:
        bad_conversion: {
            length = wcslen(start);
            total += length;

            if (length != 0 && (*write)(arg, start, length) == NULL) {
                return -1;
            }

            return total;
        }
        }

        width = length;

        if (f.justify != JUSTIFY_LEFT) {
            fill = f.justify == JUSTIFY_ZERO ? L'0' : L' ';

            // The sign goes before the zeros
            if ((*p == L'+' || *p == L'-' || *p == L' ') && fill == L'0') {
                if ((*write)(arg, p, 1) == NULL) {
                    return -1;
                }

                p++;
                length--;
            }

            while (width < f.width) {
                if ((*write)(arg, &fill, 1) == NULL) {
                    return -1;
                }

                width++;
            }
        }

        if (length != 0 && (*write)(arg, p, length) == NULL) {
            return -1;
        }

        if (f.justify == JUSTIFY_LEFT) {
            while (width < f.width) {
                wchar_t blank = L' ';

                if ((*write)(arg, &blank, 1) == NULL) {
                    return -1;
                }

                width++;
            }
        }

        total += width;
    }

    return total;
}

void* __wStringWrite(void* arg, const wchar_t* str, size_t len) {
    __wOutStr* out = (__wOutStr*)arg;
    size_t n = out->len + len <= out->max_len ? len : out->max_len - out->len;

    void* end = wmemcpy(out->str + out->len, str, n);

    out->len += n;
    return end;
}

int swprintf(wchar_t* str, size_t size, const wchar_t* format, ...) {
    va_list args;
    __wOutStr out;
    int len;

    va_start(args, format);

    out.str = str;
    out.max_len = size;
    out.len = 0;

    len = __wpformatter(__wStringWrite, &out, format, args);

    if (len >= 0) {
        if ((size_t)len < size) {
            str[len] = L'\0';
        } else {
            str[size - 1] = L'\0';
            len = -1;
        }
    }

    return len;
}
