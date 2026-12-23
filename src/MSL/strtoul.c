#include <ctype.h>
#include <limits.h>
#include <stdio.h>

#include <internal/strtoul.h>

// Names in this file are guesses, except for the two functions

enum {
    STATE_START = 1 << 0,
    STATE_CHECK_ZERO = 1 << 1,
    STATE_LEADING_ZERO = 1 << 2,
    STATE_NEED_DIGIT = 1 << 3,
    STATE_DIGITS = 1 << 4,
    STATE_DONE = 1 << 5,
    STATE_FAILURE = 1 << 6,
};

#define IS_FINAL(state) ((state) & (STATE_DONE | STATE_FAILURE))
#define IS_SUCCESS(state)                                                      \
    ((state) & (STATE_LEADING_ZERO | STATE_DIGITS | STATE_DONE))

#define GET_CHAR() (*read)(arg, 0, __GetChar)
#define UNGET_CHAR(c) (*read)(arg, c, __UngetChar)

u32 __strtoul(int base, int max_width, __ReadProc read, void* arg,
              int* chars_scanned, BOOL* negative, BOOL* overflow) {
    int state = STATE_START;
    int count = 0;
    int spaces = 0;
    u32 value = 0;
    u32 limit = 0;
    int c;

    *negative = *overflow = FALSE;

    if (base < 0 || base == 1 || base > 36 || max_width < 1) {
        state = STATE_FAILURE;
    } else {
        count++;
        c = GET_CHAR();
    }

    if (base != 0) {
        limit = 0xFFFFFFFF / base;
    }

    while (count <= max_width && c != EOF && !IS_FINAL(state)) {
        switch (state) {
        case STATE_START: {
            if (isspace(c)) {
                c = GET_CHAR();
                spaces++;
                break;
            }

            if (c == '+') {
                count++;
                c = GET_CHAR();
            } else if (c == '-') {
                count++;
                c = GET_CHAR();
                *negative = TRUE;
            }

            state = STATE_CHECK_ZERO;
            break;
        }

        case STATE_CHECK_ZERO: {
            if (base == 0 || base == 16) {
                if (c == '0') {
                    state = STATE_LEADING_ZERO;
                    count++;
                    c = GET_CHAR();
                    break;
                }
            }

            state = STATE_NEED_DIGIT;
            break;
        }

        case STATE_LEADING_ZERO: {
            if (c == 'X' || c == 'x') {
                base = 16;
                state = STATE_NEED_DIGIT;
                count++;
                c = GET_CHAR();
                break;
            }

            if (base == 0) {
                base = 8;
            }

            state = STATE_DIGITS;
            break;
        }

        case STATE_NEED_DIGIT:
        case STATE_DIGITS: {
            if (base == 0) {
                base = 10;
            }

            if (limit == 0) {
                limit = 0xFFFFFFFF / base;
            }

            if (isdigit(c)) {
                c -= '0';

                if (c >= base) {
                    state = state == STATE_DIGITS ? STATE_DONE : STATE_FAILURE;
                    c += '0';
                    break;
                }
            } else {
                if (!isalpha(c) || toupper(c) - 'A' + 10 >= base) {
                    if (state == STATE_DIGITS) {
                        state = STATE_DONE;
                    } else {
                        state = STATE_FAILURE;
                    }
                    break;
                }

                c = toupper(c) - 'A' + 10;
            }

            if (value > limit) {
                *overflow = TRUE;
            }

            value *= base;

            if (c > 0xFFFFFFFF - value) {
                *overflow = TRUE;
            }

            value += c;
            state = STATE_DIGITS;
            count++;
            c = GET_CHAR();
            break;
        }
        }
    }

    if (!IS_SUCCESS(state)) {
        value = 0;
        *chars_scanned = 0;
    } else {
        *chars_scanned = count + spaces - 1;
    }

    UNGET_CHAR(c);
    return value;
}

u64 __strtoull(int base, int max_width, __ReadProc read, void* arg,
               int* chars_scanned, BOOL* negative, BOOL* overflow) {
    int state = STATE_START;
    int count = 0;
    int spaces = 0;
    u64 value = 0;
    u64 limit = 0;
    int c;

    *negative = *overflow = FALSE;

    if (base < 0 || base == 1 || base > 36 || max_width < 1) {
        state = STATE_FAILURE;
    } else {
        count++;
        c = GET_CHAR();
    }

    if (base != 0) {
        limit = 0xFFFFFFFFFFFFFFFF / base;
    }

    while (count <= max_width && c != EOF && !IS_FINAL(state)) {
        switch (state) {
        case STATE_START: {
            if (isspace(c)) {
                c = GET_CHAR();
                spaces++;
                break;
            }

            if (c == '+') {
                count++;
                c = GET_CHAR();
            } else if (c == '-') {
                count++;
                c = GET_CHAR();
                *negative = TRUE;
            }

            state = STATE_CHECK_ZERO;
            break;
        }

        case STATE_CHECK_ZERO: {
            if (base == 0 || base == 16) {
                if (c == '0') {
                    state = STATE_LEADING_ZERO;
                    count++;
                    c = GET_CHAR();
                    break;
                }
            }

            state = STATE_NEED_DIGIT;
            break;
        }

        case STATE_LEADING_ZERO: {
            if (c == 'X' || c == 'x') {
                base = 16;
                state = STATE_NEED_DIGIT;
                count++;
                c = GET_CHAR();
                break;
            }

            if (base == 0) {
                base = 8;
            }

            state = STATE_DIGITS;
            break;
        }

        case STATE_NEED_DIGIT:
        case STATE_DIGITS: {
            if (base == 0) {
                base = 10;
            }

            if (!limit) {
                limit = 0xFFFFFFFFFFFFFFFF / base;
            }

            if (isdigit(c)) {
                c -= '0';

                if (c >= base) {
                    state = state == STATE_DIGITS ? STATE_DONE : STATE_FAILURE;
                    c += '0';
                    break;
                }
            } else {
                if (!isalpha(c) || toupper(c) - 'A' + 10 >= base) {
                    if (state == STATE_DIGITS) {
                        state = STATE_DONE;
                    } else {
                        state = STATE_FAILURE;
                    }
                    break;
                }

                c = toupper(c) - 'A' + 10;
            }

            if (value > limit) {
                *overflow = TRUE;
            }

            value *= base;

            if (c > 0xFFFFFFFFFFFFFFFF - value) {
                *overflow = TRUE;
            }

            value += c;
            state = STATE_DIGITS;
            count++;
            c = GET_CHAR();
            break;
        }
        }
    }

    if (!IS_SUCCESS(state)) {
        value = 0;
        *chars_scanned = 0;
    } else {
        *chars_scanned = count + spaces - 1;
    }

    UNGET_CHAR(c);
    return value;
}
