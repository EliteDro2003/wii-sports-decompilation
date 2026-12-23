#ifndef MSL_ANSI_FP_H
#define MSL_ANSI_FP_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define SIGDIGLEN 36

typedef struct decimal {
    char sgn;    // at 0x0
    char unused; // at 0x1
    short exp;   // at 0x2
    struct {
        u8 length;          // at 0x0
        u8 text[SIGDIGLEN]; // at 0x1
        u8 unused;          // at 0x25
    } sig;                  // at 0x4
} decimal;

typedef struct decform {
    char style;   // at 0x0
    char unused;  // at 0x1
    short digits; // at 0x2
} decform;

void __ull2dec(decimal*, u64);
void __timesdec(decimal*, const decimal*, const decimal*);
void __str2dec(decimal*, const char*, short);
void __two_exp(decimal*, int);
int __equals_dec(const decimal*, const decimal*);
int __less_dec(const decimal*, const decimal*);
void __minus_dec(decimal*, const decimal*, const decimal*);
void __num2dec_internal(decimal*, double);
void __num2dec(const decform*, double, decimal*);
double __dec2num(const decimal*);

#ifdef __cplusplus
}
#endif
#endif
