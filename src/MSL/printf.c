#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <internal/ansi_fp.h>
#include <internal/ansi_files.h>
#include <internal/direct_io.h>
#include <internal/mbstring.h>
#include <internal/wchar_io.h>

// Names in this file are guesses, except for the functions with symbols

#define BUFFER_SIZE 512

// The longest text of one number
#define MAX_LENGTH 509

// The number of digits asked from __num2dec()
#define MAX_DIGITS 32

#define BAD_CONVERSION 0xFF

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
    u8 justify;       // at 0x0
    u8 sign;          // at 0x1
    u8 has_precision; // at 0x2
    u8 alternate;     // at 0x3
    u8 size;          // at 0x4
    u8 conversion;    // at 0x5
    int width;        // at 0x8
    int precision;    // at 0xC
} PrintFormat;

static const char* parse_format(const char* format, va_list args,
                                PrintFormat* out) {
    const char* s = format;
    int c;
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

    if (c == '%') {
        f.conversion = c;
        *out = f;
        return s + 1;
    }

    for (;;) {
        found = TRUE;

        switch (c) {
        case '-': {
            f.justify = JUSTIFY_LEFT;
            break;
        }

        case '+': {
            f.sign = SIGN_PLUS;
            break;
        }

        case ' ': {
            if (f.sign != SIGN_PLUS) {
                f.sign = SIGN_SPACE;
            }
            break;
        }

        case '#': {
            f.alternate = TRUE;
            break;
        }

        case '0': {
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

    if (c == '*') {
        f.width = va_arg(args, int);

        if (f.width < 0) {
            f.justify = JUSTIFY_LEFT;
            f.width = -f.width;
        }

        c = *++s;
    } else {
        while (isdigit(c)) {
            f.width = f.width * 10 + (c - '0');
            c = *++s;
        }
    }

    if (f.width > MAX_LENGTH) {
        f.conversion = BAD_CONVERSION;
        *out = f;
        return s + 1;
    }

    if (c == '.') {
        f.has_precision = TRUE;
        c = *++s;

        if (c == '*') {
            f.precision = va_arg(args, int);

            if (f.precision < 0) {
                f.has_precision = FALSE;
            }

            c = *++s;
        } else {
            while (isdigit(c)) {
                f.precision = f.precision * 10 + (c - '0');
                c = *++s;
            }
        }
    }

    found = TRUE;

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

    case 't': {
        f.size = SIZE_PTRDIFF;
        break;
    }

    case 'z': {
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
    case 'd':
    case 'i':
    case 'u':
    case 'o':
    case 'x':
    case 'X': {
        if (f.size == SIZE_LONG_DOUBLE) {
            f.conversion = BAD_CONVERSION;
            break;
        }

        if (!f.has_precision) {
            f.precision = 1;
        } else if (f.justify == JUSTIFY_ZERO) {
            f.justify = JUSTIFY_RIGHT;
        }
        break;
    }

    case 'f':
    case 'F': {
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

    case 'a':
    case 'A': {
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

    case 'g':
    case 'G': {
        if (f.precision == 0) {
            f.precision = 1;
        }
        // fall through
    }

    case 'e':
    case 'E': {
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

    case 'p': {
        f.conversion = 'x';
        f.alternate = TRUE;
        f.size = SIZE_LONG;
        f.precision = 8;
        break;
    }

    case 'c': {
        if (f.size == SIZE_LONG) {
            f.size = SIZE_WCHAR;
        } else if (f.has_precision || f.size != SIZE_NORMAL) {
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
        break;
    }

    case 'n': {
        if (f.size == SIZE_LONG_DOUBLE) {
            f.conversion = BAD_CONVERSION;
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

static char* long2str(long num, char* buffer, PrintFormat f) {
    u32 value = num;
    u32 base;
    char* p;
    int numDigits;
    int digit;
    BOOL negative = FALSE;

    p = buffer;
    *--p = '\0';
    numDigits = 0;

    if (num == 0 && f.precision == 0 && !(f.alternate && f.conversion == 'o')) {
        return p;
    }

    switch (f.conversion) {
    case 'd':
    case 'i': {
        base = 10;

        if (num < 0) {
            if (value != 0x80000000) {
                value = -value;
            }

            negative = TRUE;
        }
        break;
    }

    case 'o': {
        base = 8;
        f.sign = SIGN_MINUS;
        break;
    }

    case 'u': {
        base = 10;
        f.sign = SIGN_MINUS;
        break;
    }

    case 'x':
    case 'X': {
        base = 16;
        f.sign = SIGN_MINUS;
        break;
    }
    }

    do {
        digit = value % base;
        value /= base;

        if (digit < 10) {
            digit += '0';
        } else {
            digit -= 10;

            if (f.conversion == 'x') {
                digit += 'a';
            } else {
                digit += 'A';
            }
        }

        *--p = digit;
        numDigits++;
    } while (value != 0);

    if (base == 8 && f.alternate && *p != '0') {
        *--p = '0';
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
        *--p = '0';
        numDigits++;
    }

    if (base == 16 && f.alternate) {
        *--p = f.conversion;
        *--p = '0';
    }

    if (negative) {
        *--p = '-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = '+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = ' ';
    }

    return p;
}

static char* longlong2str(s64 num, char* buffer, PrintFormat f) {
    u64 value = num;
    u64 base;
    char* p;
    int numDigits;
    int digit;
    BOOL negative = FALSE;

    p = buffer;
    *--p = '\0';
    numDigits = 0;

    if (num == 0 && f.precision == 0 && !(f.alternate && f.conversion == 'o')) {
        return p;
    }

    switch (f.conversion) {
    case 'd':
    case 'i': {
        base = 10;

        if (num < 0) {
            if (value != 0x8000000000000000) {
                value = -value;
            }

            negative = TRUE;
        }
        break;
    }

    case 'o': {
        base = 8;
        f.sign = SIGN_MINUS;
        break;
    }

    case 'u': {
        base = 10;
        f.sign = SIGN_MINUS;
        break;
    }

    case 'x':
    case 'X': {
        base = 16;
        f.sign = SIGN_MINUS;
        break;
    }
    }

    do {
        digit = value % base;
        value /= base;

        if (digit < 10) {
            digit += '0';
        } else {
            digit -= 10;

            if (f.conversion == 'x') {
                digit += 'a';
            } else {
                digit += 'A';
            }
        }

        *--p = digit;
        numDigits++;
    } while (value != 0);

    if (base == 8 && f.alternate && *p != '0') {
        *--p = '0';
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
        *--p = '0';
        numDigits++;
    }

    if (base == 16 && f.alternate) {
        *--p = f.conversion;
        *--p = '0';
    }

    if (negative) {
        *--p = '-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = '+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = ' ';
    }

    return p;
}

static char* double2hex(long double num, char* buffer, PrintFormat f) {
    PrintFormat expFormat;
    decform form;
    decimal d;
    char point = *__lconv.decimal_point;
    char* p;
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
        strcpy(p, "0x0p0");
        return p;
    }

    if (d.sig.text[0] == 'I') {
        if (d.sgn) {
            p = buffer - 5;

            if (f.conversion == 'A') {
                strcpy(p, "-INF");
            } else {
                strcpy(p, "-inf");
            }
        } else {
            p = buffer - 4;

            if (f.conversion == 'A') {
                strcpy(p, "INF");
            } else {
                strcpy(p, "inf");
            }
        }

        return p;
    }

    if (d.sig.text[0] == 'N') {
        if (d.sgn) {
            p = buffer - 5;

            if (f.conversion == 'A') {
                strcpy(p, "-NAN");
            } else {
                strcpy(p, "-nan");
            }
        } else {
            p = buffer - 4;

            if (f.conversion == 'A') {
                strcpy(p, "NAN");
            } else {
                strcpy(p, "nan");
            }
        }

        return p;
    }

    expFormat.justify = JUSTIFY_RIGHT;
    expFormat.sign = SIGN_PLUS;
    expFormat.has_precision = FALSE;
    expFormat.alternate = FALSE;
    expFormat.size = SIZE_NORMAL;
    expFormat.conversion = 'd';
    expFormat.width = 0;
    expFormat.precision = 1;

    exponent = (((u32)((u8*)&num)[0] << 25) | ((u32)((u8*)&num)[1] << 17)) >> 21;
    exponent -= 1023;

    p = long2str(exponent, buffer, expFormat);

    if (f.conversion == 'a') {
        *--p = 'p';
    } else {
        *--p = 'P';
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
                digit += '0';
            } else if (f.conversion == 'a') {
                digit += 'a' - 10;
            } else {
                digit += 'A' - 10;
            }
        } else {
            digit = '0';
        }

        *--p = digit;
    }

    if (f.precision != 0 || f.alternate) {
        *--p = point;
    }

    *--p = '1';

    if (f.conversion == 'a') {
        *--p = 'x';
    } else {
        *--p = 'X';
    }

    *--p = '0';

    if (d.sgn) {
        *--p = '-';
    } else if (f.sign == SIGN_PLUS) {
        *--p = '+';
    } else if (f.sign == SIGN_SPACE) {
        *--p = ' ';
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

static char* float2str(long double num, char* buffer, PrintFormat f) {
    decimal d;
    decform form;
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
            p = buffer - 5;

            if (isupper(f.conversion)) {
                strcpy(p, "-INF");
            } else {
                strcpy(p, "-inf");
            }
        } else {
            p = buffer - 4;

            if (isupper(f.conversion)) {
                strcpy(p, "INF");
            } else {
                strcpy(p, "inf");
            }
        }

        return p;
    }

    case 'N': {
        if (d.sgn) {
            p = buffer - 5;

            if (isupper(f.conversion)) {
                strcpy(p, "-NAN");
            } else {
                strcpy(p, "-nan");
            }
        } else {
            p = buffer - 4;

            if (isupper(f.conversion)) {
                strcpy(p, "NAN");
            } else {
                strcpy(p, "nan");
            }
        }

        return p;
    }
    }

    d.exp += d.sig.length - 1;

    p = buffer;
    *--p = '\0';

    switch (f.conversion) {
    case 'g':
    case 'G': {
        if (d.sig.length > f.precision) {
            round_decimal(&d, f.precision);
        }

        if (d.exp < -4 || d.exp >= f.precision) {
            if (f.alternate) {
                f.precision--;
            } else {
                f.precision = d.sig.length - 1;
            }

            if (f.conversion == 'g') {
                f.conversion = 'e';
            } else {
                f.conversion = 'E';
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

    case 'e':
    case 'E':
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

        if (buffer - p + f.precision > MAX_LENGTH) {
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

    case 'f':
    case 'F':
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

    return p;
}

int __pformatter(__WriteProc write, void* arg, const char* format,
                 va_list args) {
    int length;
    int total = 0;
    int width;
    const char* start;
    const char* s = format;
    char* p;
    PrintFormat f;
    long value;
    s64 llvalue;
    long double real;
    char buffer[BUFFER_SIZE];
    char fill = ' ';

    while (*s != '\0') {
        start = strchr(s, '%');

        if (start == NULL) {
            length = strlen(s);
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
        case 'd':
        case 'i': {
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

            if (f.size == SIZE_CHAR) {
                value = (s8)value;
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

        case 'o':
        case 'u':
        case 'x':
        case 'X': {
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

            if (f.size == SIZE_CHAR) {
                value = (u8)value;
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

        case 'f':
        case 'F':
        case 'e':
        case 'E':
        case 'g':
        case 'G': {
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

        case 'a':
        case 'A': {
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

        case 's': {
            if (f.size == SIZE_WCHAR) {
                wchar_t* wide = va_arg(args, wchar_t*);

                if (wide == NULL) {
                    wide = L"";
                }

                if ((int)wcstombs(buffer, wide, BUFFER_SIZE) < 0) {
                    goto bad_conversion;
                }

                p = buffer;
            } else {
                p = va_arg(args, char*);
            }

            if (p == NULL) {
                p = "";
            }

            if (f.alternate) {
                // A string that starts with its length
                length = (u8)*p++;

                if (f.has_precision && length > f.precision) {
                    length = f.precision;
                }
            } else if (f.has_precision) {
                char* end;

                length = f.precision;
                end = (char*)memchr(p, '\0', length);

                if (end != NULL) {
                    length = end - p;
                }
            } else {
                length = strlen(p);
            }
            break;
        }

        case 'n': {
            p = va_arg(args, char*);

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

        case 'c': {
            p = buffer;
            *p = va_arg(args, int);
            length = 1;
            break;
        }

        case '%': {
            p = buffer;
            *p = '%';
            length = 1;
            break;
        }

        case BAD_CONVERSION:
        default:
        bad_conversion: {
            length = strlen(start);
            total += length;

            if (length != 0 && (*write)(arg, start, length) == NULL) {
                return -1;
            }

            return total;
        }
        }

        width = length;

        if (f.justify != JUSTIFY_LEFT) {
            fill = f.justify == JUSTIFY_ZERO ? '0' : ' ';

            // The sign goes before the zeros
            if ((*p == '+' || *p == '-' || *p == ' ') && fill == '0') {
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
                char blank = ' ';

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

void* __FileWrite(void* arg, const char* str, size_t len) {
    return len == __fwrite(str, 1, len, (FILE*)arg) ? arg : NULL;
}

void* __StringWrite(void* arg, const char* str, size_t len) {
    __OutStr* out = (__OutStr*)arg;
    size_t n = out->len + len <= out->max_len ? len : out->max_len - out->len;

    memcpy(out->str + out->len, str, n);
    out->len += n;
    return (void*)1;
}

int vprintf(const char* format, va_list args) {
    if (fwide(stdout, -1) >= 0) {
        return -1;
    }

    return __pformatter(__FileWrite, stdout, format, args);
}

int vsnprintf(char* str, size_t size, const char* format, va_list args) {
    __OutStr out;
    int len;

    out.str = str;
    out.max_len = size;
    out.len = 0;

    len = __pformatter(__StringWrite, &out, format, args);

    if (str != NULL) {
        if ((size_t)len < size) {
            str[len] = '\0';
        } else if (size != 0) {
            str[size - 1] = '\0';
        }
    }

    return len;
}

int vsprintf(char* str, const char* format, va_list args) {
    return vsnprintf(str, 0xFFFFFFFF, format, args);
}

int snprintf(char* str, size_t size, const char* format, ...) {
    va_list args;

    va_start(args, format);
    return vsnprintf(str, size, format, args);
}

int sprintf(char* str, const char* format, ...) {
    va_list args;

    va_start(args, format);
    return vsnprintf(str, 0xFFFFFFFF, format, args);
}
