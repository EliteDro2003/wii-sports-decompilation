#include <math.h>

#include <internal/ansi_fp.h>
#include <internal/fdlibm.h>

#define DBL_BITS 53
#define DBL_MAX 1.7976931348623157e308

static inline int count_trailing_zeros32(u32 x) {
    return 32 - __cntlzw(~x & (x - 1));
}

static inline int count_trailing_zeros(double x) {
    u32* p = (u32*)&x;
    u32 low;
    int count;
    u32 high;

    high = p[0] | 0x00100000;
    low = p[1];
    count = count_trailing_zeros32(low);

    if (low == 0) {
        count = count_trailing_zeros32(high) + 32;
    }

    return count;
}

// Adds one to the last digit and carries
static inline void round_up(decimal* d) {
    u8* first = d->sig.text;
    u8* p = first + d->sig.length - 1;

    for (;;) {
        if (*p < 9) {
            (*p)++;
            break;
        }

        if (p == first) {
            *p = 1;
            d->exp++;
            break;
        }

        *p-- = 0;
    }
}

// 1 to round up, -1 to round down
static inline int must_round(const decimal* d, int digits) {
    const u8* end;
    const u8* p = d->sig.text + digits;

    if (*p > 5) {
        return 1;
    }

    if (*p < 5) {
        return -1;
    }

    end = d->sig.text + d->sig.length;

    for (p++; p < end; p++) {
        if (*p != 0) {
            return 1;
        }
    }

    if (d->sig.text[digits - 1] & 1) {
        return 1;
    }

    return -1;
}

void __ull2dec(decimal* d, u64 value) {
    u8* p1;
    u8* p2;
    u8 temp;

    d->sgn = 0;
    d->sig.length = 0;

    while (value != 0) {
        d->sig.text[d->sig.length++] = value % 10;
        value /= 10;
    }

    p1 = d->sig.text;
    p2 = d->sig.text + d->sig.length;

    while (p1 < --p2) {
        temp = *p1;
        *p1 = *p2;
        *p2 = temp;
        p1++;
    }

    d->exp = d->sig.length - 1;
}

void __timesdec(decimal* result, const decimal* x, const decimal* y) {
    u32 sum = 0;
    u8 digits[SIGDIGLEN * 2];
    int i = x->sig.length + y->sig.length - 1;
    u8* p = digits + i + 1;
    u8* end = p;

    result->sgn = 0;

    while (i > 0) {
        int k = y->sig.length - 1;
        int j = i - k - 1;
        int n;
        int left;
        const u8* px;
        const u8* py;

        if (j < 0) {
            j = 0;
            k = i - 1;
        }

        px = x->sig.text + j;
        py = y->sig.text + k;
        n = k + 1;
        left = x->sig.length - j;

        if (n > left) {
            n = left;
        }

        for (; n > 0; n--) {
            sum += *px++ * *py--;
        }

        *--p = sum % 10;
        sum /= 10;
        i--;
    }

    result->exp = x->exp + y->exp;

    if (sum != 0) {
        *--p = sum;
        result->exp++;
    }

    for (i = 0; i < SIGDIGLEN && p < end; i++) {
        result->sig.text[i] = *p++;
    }

    result->sig.length = i;

    if (p < end && *p >= 5) {
        if (*p == 5) {
            const u8* q;

            for (q = p + 1; q < end; q++) {
                if (*q != 0) {
                    goto round;
                }
            }

            if ((*(p - 1) & 1) == 0) {
                return;
            }
        }

    round:
        round_up(result);
    }
}

void __str2dec(decimal* d, const char* s, short exp) {
    int i;

    d->exp = exp;
    d->sgn = 0;

    for (i = 0; i < SIGDIGLEN && *s != '\0';) {
        d->sig.text[i++] = *s++ - '0';
    }

    d->sig.length = i;

    if (*s != '\0') {
        if (*s < 5) {
            return;
        }

        if (*s <= 5) {
            const char* p = s + 1;

            while (*p != '\0') {
                if (*p != '0') {
                    goto round;
                }

                p++;
            }

            if ((d->sig.text[i - 1] & 1) == 0) {
                return;
            }
        }

    round:
        round_up(d);
    }
}

// 2 to the power of exp
void __two_exp(decimal* result, int exp) {
    switch (exp) {
    case -64:
        __str2dec(result, "542101086242752217003726400434970855712890625", -20);
        return;
    case -53:
        __str2dec(result, "11102230246251565404236316680908203125", -16);
        return;
    case -32:
        __str2dec(result, "23283064365386962890625", -10);
        return;
    case -16:
        __str2dec(result, "152587890625", -5);
        return;
    case -8:
        __str2dec(result, "390625", -3);
        return;
    case -7:
        __str2dec(result, "78125", -3);
        return;
    case -6:
        __str2dec(result, "15625", -2);
        return;
    case -5:
        __str2dec(result, "3125", -2);
        return;
    case -4:
        __str2dec(result, "625", -2);
        return;
    case -3:
        __str2dec(result, "125", -1);
        return;
    case -2:
        __str2dec(result, "25", -1);
        return;
    case -1:
        __str2dec(result, "5", -1);
        return;
    case 0:
        __str2dec(result, "1", 0);
        return;
    case 1:
        __str2dec(result, "2", 0);
        return;
    case 2:
        __str2dec(result, "4", 0);
        return;
    case 3:
        __str2dec(result, "8", 0);
        return;
    case 4:
        __str2dec(result, "16", 1);
        return;
    case 5:
        __str2dec(result, "32", 1);
        return;
    case 6:
        __str2dec(result, "64", 1);
        return;
    case 7:
        __str2dec(result, "128", 2);
        return;
    case 8:
        __str2dec(result, "256", 2);
        return;

    default: {
        decimal factor;

        __two_exp(&factor, exp / 2);
        __timesdec(result, &factor, &factor);

        if (exp & 1) {
            decimal square = *result;

            if (exp > 0) {
                __str2dec(&factor, "2", 0);
            } else {
                __str2dec(&factor, "5", -1);
            }

            __timesdec(result, &square, &factor);
        }
    }
    }
}

int __equals_dec(const decimal* x, const decimal* y) {
    if (x->sig.text[0] == 0) {
        return y->sig.text[0] == 0;
    }

    if (y->sig.text[0] == 0) {
        return x->sig.text[0] == 0;
    }

    if (x->exp == y->exp) {
        int i;
        int n = x->sig.length;

        if (n > y->sig.length) {
            n = y->sig.length;
        }

        for (i = 0; i < n; i++) {
            if (x->sig.text[i] != y->sig.text[i]) {
                return 0;
            }
        }

        // The rest of the longer one must be zeros
        if (n == x->sig.length) {
            x = y;
        }

        for (; i < x->sig.length; i++) {
            if (x->sig.text[i] != 0) {
                return 0;
            }
        }

        return 1;
    }

    return 0;
}

int __less_dec(const decimal* x, const decimal* y) {
    if (x->sig.text[0] == 0) {
        return y->sig.text[0] != 0;
    }

    if (y->sig.text[0] == 0) {
        return 0;
    }

    if (x->exp == y->exp) {
        int i;
        int n = x->sig.length;

        if (n > y->sig.length) {
            n = y->sig.length;
        }

        for (i = 0; i < n; i++) {
            if (x->sig.text[i] < y->sig.text[i]) {
                return 1;
            }

            if (y->sig.text[i] < x->sig.text[i]) {
                return 0;
            }
        }

        if (n == x->sig.length) {
            for (; i < y->sig.length; i++) {
                if (y->sig.text[i] != 0) {
                    return 1;
                }
            }
        }

        return 0;
    }

    return x->exp < y->exp;
}

void __minus_dec(decimal* z, const decimal* x, const decimal* y) {
    int n;
    int shift;
    int digits;
    u8* first;
    u8* p;
    const u8* yfirst;
    const u8* py;
    const u8* yend;

    *z = *x;

    if (y->sig.text[0] == 0) {
        return;
    }

    n = z->sig.length;

    if (n < y->sig.length) {
        n = y->sig.length;
    }

    shift = z->exp - y->exp;
    n += shift;

    if (n > SIGDIGLEN) {
        n = SIGDIGLEN;
    }

    while (z->sig.length < n) {
        z->sig.text[z->sig.length++] = 0;
    }

    first = z->sig.text;
    p = first + n;
    digits = y->sig.length + shift;

    if (digits < n) {
        p = first + digits;
    }

    yfirst = y->sig.text;
    py = yfirst + ((p - first) - shift);
    yend = py;

    while (p > first && py > yfirst) {
        p--;
        py--;

        if (*p < *py) {
            u8* q = p - 1;

            while (*q == 0) {
                q--;
            }

            while (q != p) {
                (*q)--;
                *++q += 10;
            }
        }

        *p -= *py;
    }

    // Round with the digits of y that did not fit
    digits = yend - yfirst;

    if (digits < y->sig.length) {
        int down = 0;

        if (*yend < 5) {
            down = 1;
        } else if (*yend == 5) {
            const u8* q = yend + 1;
            const u8* end = y->sig.text + y->sig.length;

            for (; q < end; q++) {
                if (*q != 0) {
                    goto trim;
                }
            }

            p = first + digits + shift - 1;

            if (*p & 1) {
                down = 1;
            }
        }

        if (down) {
            if (*p < 1) {
                u8* q = p - 1;

                while (*q == 0) {
                    q--;
                }

                while (q != p) {
                    (*q)--;
                    *++q += 10;
                }
            }

            (*p)--;
        }
    }

trim:
    for (p = first; *p == 0; p++) {
        ;
    }

    if (p > first) {
        u8* end;
        u8 zeros = p - first;

        z->exp -= zeros;
        end = first + z->sig.length;

        for (; p < end; p++) {
            *first++ = *p;
        }

        z->sig.length -= zeros;
    }

    first = z->sig.text;

    for (p = first + z->sig.length; p > first;) {
        if (*--p != 0) {
            break;
        }
    }

    z->sig.length = p - first + 1;
}

void __num2dec_internal(decimal* d, double x) {
    char sgn = __signbitd(x) != 0;

    if (x == 0.0) {
        d->sgn = sgn;
        d->exp = 0;
        d->sig.length = 1;
        d->sig.text[0] = 0;
        return;
    }

    if (!(__fpclassifyd(x) > FP_INFINITE)) {
        d->sgn = sgn;
        d->exp = 0;
        d->sig.length = 1;
        d->sig.text[0] = __fpclassifyd(x) == FP_NAN ? 'N' : 'I';
        return;
    }

    if (sgn != 0) {
        x = -x;
    }

    {
        int exp;
        double frac = frexp(x, &exp);
        int bits = DBL_BITS - count_trailing_zeros(frac);
        decimal digits;
        decimal power;

        __two_exp(&power, exp - bits);
        __ull2dec(&digits, ldexp(frac, bits));
        __timesdec(d, &digits, &power);
        d->sgn = sgn;
    }
}

void __num2dec(const decform* form, double x, decimal* d) {
    short digits = form->digits;
    int i;

    __num2dec_internal(d, x);

    // Infinity and NaN hold a letter
    if (d->sig.text[0] > 9) {
        return;
    }

    if (digits > SIGDIGLEN) {
        digits = SIGDIGLEN;
    }

    if (digits > 0 && digits < d->sig.length) {
        int round = must_round(d, digits);
        d->sig.length = digits;

        // round_up() written out: the helper gives two swapped registers here
        if (round >= 0) {
            u8* first = d->sig.text;
            u8* p;

            p = first + digits - 1;

            for (;;) {
                if (*p < 9) {
                    (*p)++;
                    break;
                }

                if (p == first) {
                    *p = 1;
                    d->exp++;
                    break;
                }

                *p-- = 0;
            }
        }
    }

    while (d->sig.length < digits) {
        d->sig.text[d->sig.length++] = 0;
    }

    d->exp -= d->sig.length - 1;

    for (i = 0; i < d->sig.length; i++) {
        d->sig.text[i] += '0';
    }
}

double __dec2num(const decimal* d) {
    if (d->sig.length <= 0) {
        return copysign(0.0, d->sgn == 0 ? 1.0 : -1.0);
    }

    switch (d->sig.text[0]) {
    case '0':
        return copysign(0.0, d->sgn == 0 ? 1.0 : -1.0);

    case 'I':
        return copysign(*(float*)__float_huge, d->sgn == 0 ? 1.0 : -1.0);

    case 'N': {
        double result;

        *(u64*)&result = 0x7FF0000000000000;

        if (d->sgn != 0) {
            *(u64*)&result |= 0x8000000000000000;
        }

        *(u32*)&result |= 0x00080000;
        return result;
    }
    }

    {
        static double pow_10[8] = {1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};

        decimal dec = *d;
        u8* p = dec.sig.text;
        u8* end = p + dec.sig.length;
        decimal max;
        double result;
        double next;
        int exp;

        for (; p < end; p++) {
            *p -= '0';
        }

        dec.exp += dec.sig.length - 1;
        exp = dec.exp;

        __str2dec(&max, "179769313486231580793728714053034151", 308);

        if (__less_dec(&max, &dec)) {
            return copysign(*(float*)__float_huge, d->sgn == 0 ? 1.0 : -1.0);
        }

        p = dec.sig.text;
        result = *p++;

        while (p < end) {
            u32 value = 0;
            int i;
            int n = (end - p) % 8;
            double scaled;
            double sum;

            if (n == 0) {
                n = 8;
            }

            for (i = 0; i < n; i++) {
                value = value * 10 + *p++;
            }

            scaled = result * pow_10[n - 1];
            sum = scaled + value;

            if (value != 0 && scaled == sum) {
                break;
            }

            result = sum;
            exp -= n;
        }

        if (exp < 0) {
            result /= pow(5.0, -exp);
        } else {
            result *= pow(5.0, exp);
        }

        result = ldexp(result, exp);

        if (__fpclassifyd(result) == FP_INFINITE) {
            result = DBL_MAX;
        }

        {
            decimal guess1;
            decimal guess2;
            decimal diff1;
            decimal diff2;
            int up = 0;

            __num2dec_internal(&guess1, result);

            if (__equals_dec(&guess1, &dec)) {
                goto done;
            }

            if (__less_dec(&guess1, &dec)) {
                up = 1;
            }

            next = result;

            for (;;) {
                if (up) {
                    *(u64*)&next += 1;

                    if (__fpclassifyd(next) != FP_INFINITE) {
                        ;
                    } else {
                        goto done;
                    }
                } else {
                    *(u64*)&next -= 1;
                }

                __num2dec_internal(&guess2, next);

                if (up && !__less_dec(&guess2, &dec)) {
                    break;
                }

                if (!up && !__less_dec(&dec, &guess2)) {
                    double temp = result;

                    diff1 = guess1;
                    guess1 = guess2;
                    guess2 = diff1;
                    result = next;
                    next = temp;
                    break;
                }

                guess1 = guess2;
                result = next;
            }

            __minus_dec(&diff1, &dec, &guess1);
            __minus_dec(&diff2, &guess2, &dec);

            if (__equals_dec(&diff1, &diff2)) {
                if (*(u64*)&result & 1) {
                    result = next;
                }
            } else if (!__less_dec(&diff1, &diff2)) {
                result = next;
            }
        }

    done:
        if (dec.sgn != 0) {
            result = -result;
        }

        return result;
    }
}
