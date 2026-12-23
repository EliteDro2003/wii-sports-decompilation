#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <internal/ansi_fp.h>

// Names in this file are guesses, except for the functions with symbols

// Decimal digits that are kept
#define MAX_DIGITS 20

// Hexadecimal digits that fit in the mantissa of a double
#define MANTISSA_BITS 53
#define MAX_HEX_DIGITS                                                         \
    (MANTISSA_BITS % 4 != 0 ? MANTISSA_BITS / 4 + 1 : MANTISSA_BITS / 4)

#define MAX_NAN_DIGITS 32

enum {
    STATE_START = 1 << 0,
    STATE_FIRST_DIGIT = 1 << 1,
    STATE_LEADING_ZEROS = 1 << 2,
    STATE_INT_DIGITS = 1 << 3,
    STATE_NEED_FRAC_DIGIT = 1 << 4,
    STATE_FRAC_DIGITS = 1 << 5,
    STATE_EXP = 1 << 6,
    STATE_EXP_SIGN = 1 << 7,
    STATE_NEED_EXP_DIGIT = 1 << 8,
    STATE_EXP_LEADING_ZEROS = 1 << 9,
    STATE_EXP_DIGITS = 1 << 10,
    STATE_DONE = 1 << 11,
    STATE_FAILURE = 1 << 12,
    STATE_NAN = 1 << 13,
    STATE_INFINITY = 1 << 14,
    STATE_HEX = 1 << 15,
};

enum {
    HEX_START = 1 << 0,
    HEX_LEADING_ZEROS = 1 << 1,
    HEX_INT_DIGITS = 1 << 2,
    HEX_FRAC_DIGITS = 1 << 3,
    HEX_EXP = 1 << 4,
    HEX_EXP_SIGN = 1 << 5,
    HEX_NEED_EXP_DIGIT = 1 << 6,
    HEX_EXP_LEADING_ZEROS = 1 << 7,
    HEX_EXP_DIGITS = 1 << 8,
};

#define SUCCESS_STATES                                                         \
    (STATE_LEADING_ZEROS | STATE_INT_DIGITS | STATE_FRAC_DIGITS |              \
     STATE_EXP_LEADING_ZEROS | STATE_EXP_DIGITS | STATE_DONE)
#define HEX_SUCCESS_STATES                                                     \
    (HEX_LEADING_ZEROS | HEX_INT_DIGITS | HEX_FRAC_DIGITS |                    \
     HEX_EXP_LEADING_ZEROS | HEX_EXP_DIGITS)

#define IS_FINAL(state) ((state) & (STATE_DONE | STATE_FAILURE))
#define IS_FAILURE(state)                                                      \
    ((state) != STATE_HEX                                                      \
         ? !((state) & SUCCESS_STATES)                                         \
         : count - 1 <= 2 || !(hexState & HEX_SUCCESS_STATES))

#define GET_CHAR() (*read)(arg, 0, __GetChar)
#define UNGET_CHAR(c) (*read)(arg, c, __UngetChar)

// Not matching: 44 lines differ, all from two places.
// - The original compares the count of hexadecimal digits with 14 through a
//   register. Constants, typed constants, casts, inline functions and locals
//   all give an immediate, also with the other 3.0 compilers. So do pointer
//   differences, assignments in the test, 64-bit and floating-point constants.
// - The loop that copies the mantissa uses other registers and an lbzu for the
//   output. About 60 forms with pointers and indices were tried, and inline
//   functions for one byte and for the whole loop. match.py permute found
//   nothing better in 3,700 forms.
long double __strtold(int max_width, __ReadProc read, void* arg,
                      int* chars_scanned, BOOL* overflow) {
    int state = STATE_START;
    int hexState = 0;
    int count;
    int spaces = 0;
    int c;
    decimal d = {0};
    BOOL negative = FALSE;
    BOOL expNegative = FALSE;
    int hasSign = 0;
    int exponent = 0;
    int expAdjust = 0;
    int dot;
    u8* bytes;
    int hexExponent = 0;
    int nibble;
    u32 hexDigits = 0;
    BOOL hexExpNegative;
    u8 mantissa[8];

    count = 1;
    hexExpNegative = FALSE;
    dot = *(u8*)__lconv.decimal_point;
    *overflow = FALSE;
    c = GET_CHAR();

    while (count <= max_width && c != EOF && !IS_FINAL(state)) {
        switch (state) {
        case STATE_START: {
            if (isspace(c)) {
                c = GET_CHAR();
                spaces++;
                break;
            }

            switch (toupper(c)) {
            case '-': {
                negative = TRUE;
                // fall through
            }

            case '+': {
                count++;
                c = GET_CHAR();
                hasSign = 1;
                break;
            }

            case 'I': {
                count++;
                c = GET_CHAR();
                state = STATE_INFINITY;
                break;
            }

            case 'N': {
                count++;
                c = GET_CHAR();
                state = STATE_NAN;
                break;
            }

            default: {
                state = STATE_FIRST_DIGIT;
                break;
            }
            }
            break;
        }

        case STATE_INFINITY: {
            char model[] = "INFINITY";
            int i = 1;

            while (i < 8 && model[i] == toupper(c)) {
                i++;
                count++;
                c = GET_CHAR();
            }

            if (i == 3 || i == 8) {
                float result;

                if (negative) {
                    result = -(double)INFINITY;
                } else {
                    result = INFINITY;
                }

                *chars_scanned = spaces + i + hasSign;
                return result;
            }

            state = STATE_FAILURE;
            break;
        }

        case STATE_NAN: {
            int i;
            int j = 0;
            char model[] = "NAN(";
            char digits[MAX_NAN_DIGITS] = "";

            i = 1;

            while (i < 4 && model[i] == toupper(c)) {
                i++;
                count++;
                c = GET_CHAR();
            }

            if (i == 3 || i == 4) {
                long double result;

                if (i == 4) {
                    while (j < MAX_NAN_DIGITS &&
                           (isdigit(c) || isalpha(c) || c == dot)) {
                        digits[j++] = c;
                        count++;
                        c = GET_CHAR();
                    }

                    if (c != ')') {
                        state = STATE_FAILURE;
                        break;
                    }

                    j++;
                }

                digits[j] = '\0';

                if (negative) {
                    result = -nan(digits);
                } else {
                    result = nan(digits);
                }

                *chars_scanned = hasSign + i + (j + spaces);
                return result;
            }

            state = STATE_FAILURE;
            break;
        }

        case STATE_FIRST_DIGIT: {
            if (c == dot) {
                state = STATE_NEED_FRAC_DIGIT;
                count++;
                c = GET_CHAR();
                break;
            }

            if (!isdigit(c)) {
                state = STATE_FAILURE;
                break;
            }

            if (c == '0') {
                int upper;

                count++;
                upper = GET_CHAR();
                c = upper;
                upper = toupper(upper);

                if (upper == 'X') {
                    state = STATE_HEX;
                    hexState = HEX_START;
                } else {
                    state = STATE_LEADING_ZEROS;
                }
                break;
            }

            state = STATE_INT_DIGITS;
            break;
        }

        case STATE_LEADING_ZEROS: {
            if (c == '0') {
                count++;
                c = GET_CHAR();
                break;
            }

            state = STATE_INT_DIGITS;
            break;
        }

        case STATE_INT_DIGITS: {
            if (!isdigit(c)) {
                if (c == dot) {
                    state = STATE_FRAC_DIGITS;
                    count++;
                    c = GET_CHAR();
                } else {
                    state = STATE_EXP;
                }
                break;
            }

            if (d.sig.length < MAX_DIGITS) {
                d.sig.text[d.sig.length++] = c;
            } else {
                expAdjust++;
            }

            count++;
            c = GET_CHAR();
            break;
        }

        case STATE_NEED_FRAC_DIGIT: {
            if (!isdigit(c)) {
                state = STATE_FAILURE;
                break;
            }

            state = STATE_FRAC_DIGITS;
            break;
        }

        case STATE_FRAC_DIGITS: {
            if (!isdigit(c)) {
                state = STATE_EXP;
                break;
            }

            if (d.sig.length < MAX_DIGITS) {
                if (c != '0' || d.sig.length != 0) {
                    d.sig.text[d.sig.length++] = c;
                }

                expAdjust--;
            }

            count++;
            c = GET_CHAR();
            break;
        }

        case STATE_EXP: {
            if (toupper(c) == 'E') {
                state = STATE_EXP_SIGN;
                count++;
                c = GET_CHAR();
                break;
            }

            state = STATE_DONE;
            break;
        }

        case STATE_EXP_SIGN: {
            if (c == '+') {
                count++;
                c = GET_CHAR();
            } else if (c == '-') {
                count++;
                c = GET_CHAR();
                expNegative = TRUE;
            }

            state = STATE_NEED_EXP_DIGIT;
            break;
        }

        case STATE_NEED_EXP_DIGIT: {
            if (!isdigit(c)) {
                state = STATE_FAILURE;
                break;
            }

            if (c == '0') {
                state = STATE_EXP_LEADING_ZEROS;
                count++;
                c = GET_CHAR();
                break;
            }

            state = STATE_EXP_DIGITS;
            break;
        }

        case STATE_EXP_LEADING_ZEROS: {
            if (c == '0') {
                count++;
                c = GET_CHAR();
                break;
            }

            state = STATE_EXP_DIGITS;
            break;
        }

        case STATE_EXP_DIGITS: {
            if (!isdigit(c)) {
                state = STATE_DONE;
                break;
            }

            exponent = exponent * 10 + (c - '0');

            if (exponent > SHRT_MAX) {
                *overflow = TRUE;
            }

            count++;
            c = GET_CHAR();
            break;
        }

        case STATE_HEX: {
            switch (hexState) {
            case HEX_START: {
                memset(mantissa, 0, sizeof(mantissa));
                bytes = mantissa;
                hexDigits = 0;
                nibble = 0;
                hexState = HEX_LEADING_ZEROS;
                count++;
                c = GET_CHAR();
                break;
            }

            case HEX_LEADING_ZEROS: {
                if (c == '0') {
                    count++;
                    c = GET_CHAR();
                    break;
                }

                hexState = HEX_INT_DIGITS;
                break;
            }

            case HEX_INT_DIGITS: {
                if (!isxdigit(c)) {
                    if (c == dot) {
                        hexState = HEX_FRAC_DIGITS;
                        count++;
                        c = GET_CHAR();
                    } else {
                        hexState = HEX_EXP;
                    }
                    break;
                }

                if (hexDigits < MAX_HEX_DIGITS) {
                    u8 byte;
                    u8 digit;

                    hexDigits++;
                    byte = bytes[nibble / 2];
                    c = toupper(c);
                    digit = c >= 'A' ? c - 'A' + 10 : c - '0';

                    if (nibble % 2 != 0) {
                        byte |= digit;
                    } else {
                        byte |= (digit & 0xF) << 4;
                    }

                    bytes[nibble++ / 2] = byte;
                    count++;
                    c = GET_CHAR();
                } else {
                    count++;
                    c = GET_CHAR();
                }
                break;
            }

            case HEX_FRAC_DIGITS: {
                if (!isxdigit(c)) {
                    hexState = HEX_EXP;
                    break;
                }

                if (hexDigits < MAX_HEX_DIGITS) {
                    u8 byte;
                    u8 digit;

                    byte = bytes[nibble / 2];
                    c = toupper(c);
                    digit = c >= 'A' ? c - 'A' + 10 : c - '0';

                    if (nibble % 2 != 0) {
                        byte |= digit;
                    } else {
                        byte |= (digit & 0xF) << 4;
                    }

                    bytes[nibble++ / 2] = byte;
                    count++;
                    c = GET_CHAR();
                } else {
                    count++;
                    c = GET_CHAR();
                }
                break;
            }

            case HEX_EXP: {
                if (toupper(c) == 'P') {
                    hexState = HEX_EXP_SIGN;
                    count++;
                    c = GET_CHAR();
                    break;
                }

                state = STATE_DONE;
                break;
            }

            case HEX_EXP_SIGN: {
                if (c == '-') {
                    hexExpNegative = TRUE;
                } else if (c != '+') {
                    UNGET_CHAR(c);
                    count--;
                }

                hexState = HEX_NEED_EXP_DIGIT;
                count++;
                c = GET_CHAR();
                break;
            }

            case HEX_NEED_EXP_DIGIT: {
                if (!isdigit(c)) {
                    state = STATE_FAILURE;
                    break;
                }

                if (c == '0') {
                    hexState = HEX_EXP_LEADING_ZEROS;
                    count++;
                    c = GET_CHAR();
                    break;
                }

                hexState = HEX_EXP_DIGITS;
                break;
            }

            case HEX_EXP_LEADING_ZEROS: {
                if (c == '0') {
                    count++;
                    c = GET_CHAR();
                    break;
                }

                hexState = HEX_EXP_DIGITS;
                break;
            }

            case HEX_EXP_DIGITS: {
                if (!isdigit(c)) {
                    state = STATE_DONE;
                    break;
                }

                hexExponent = hexExponent * 10 + (c - '0');

                // Tests the decimal exponent, which is always zero here
                if (exponent > SHRT_MAX) {
                    *overflow = TRUE;
                }

                count++;
                c = GET_CHAR();
                break;
            }
            }
            break;
        }
        }
    }

    if (IS_FAILURE(state)) {
        *chars_scanned = 0;
    } else {
        *chars_scanned = count + spaces - 1;
    }

    UNGET_CHAR(c);

    if (hexState == 0) {
        long double result;

        if (expNegative) {
            exponent = -exponent;
        }

        {
            int n = d.sig.length;
            u8* p = &d.sig.text[n];

            while (n-- != 0 && *--p == '0') {
                expAdjust++;
            }

            d.sig.length = n + 1;

            if (d.sig.length == 0) {
                d.sig.text[d.sig.length++] = '0';
            }
        }

        exponent += expAdjust;

        if (exponent < -0x8000 || exponent > SHRT_MAX) {
            *overflow = TRUE;
        }

        if (*overflow) {
            if (expNegative) {
                return 0.0L;
            }

            if (negative) {
                return -HUGE_VAL;
            }

            return HUGE_VAL;
        }

        d.exp = exponent;
        result = __dec2num(&d);

        if (result != 0.0L && result < DBL_MIN) {
            *overflow = TRUE;
        } else if (result > DBL_MAX) {
            *overflow = TRUE;
            result = HUGE_VAL;
        }

        if (negative && (state & SUCCESS_STATES)) {
            result = -result;
        }

        return result;
    } else {
        union {
            double value;
            u8 bytes[8];
        } result;
        u8* dst = result.bytes;
        u32 i;

        if (hexExpNegative) {
            hexExponent = -hexExponent;
        }

        hexExponent += hexDigits * 4;

        // Move the leading one out of the mantissa
        for (i = 0; i < 4 && !(mantissa[0] & (0x80 >> i)); i++, hexExponent--) {
            ;
        }

        i++;

        if (i != 0) {
            u8 carry = 0;

            for (bytes = &mantissa[7]; bytes >= mantissa; bytes--) {
                u8 byte = *bytes;
                *bytes = carry | (byte << i);
                carry = byte >> (8 - i);
            }
        }

        memset(dst, 0, sizeof(result));

        // Copy the mantissa to its place behind the sign and the exponent
        {
            u8* src = mantissa;
            u8* out = &result.bytes[1];
            u32 bit;
            u8 byte;
            u32 pos;
            u32 shift;

            for (bit = 0; bit <= MANTISSA_BITS - 1; src++, bit += 8) {
                byte = *src;
                pos = bit + 12;

                if (bit + 8 > MANTISSA_BITS - 1) {
                    byte &= 0xFF << (MANTISSA_BITS - 1 - bit);
                }

                shift = pos % 8;
                *out |= (u8)(byte >> shift);
                out++;
                *out |= (u8)(byte << (8 - shift));
            }
        }

        hexExponent += 1022;

        if (hexExponent & ~0x7FF) {
            *overflow = TRUE;
            return 0.0L;
        }

        hexExponent <<= 21;
        result.bytes[0] |= (u32)hexExponent >> 25;
        result.bytes[1] |= (u32)hexExponent >> 17;

        if (negative) {
            result.bytes[0] |= 0x80;
        }

        return result.value;
    }
}

double atof(const char* str) {
    __InStr in;
    BOOL overflow;
    int scanned;
    double value;
    double size;

    in.next = str;
    in.at_end = FALSE;

    value = __strtold(INT_MAX, __StringRead, &in, &scanned, &overflow);
    size = fabs(value);

    if (overflow ||
        (value != 0.0 && (size < DBL_MIN || size > DBL_MAX))) {
        errno = ERANGE;
    }

    return value;
}
