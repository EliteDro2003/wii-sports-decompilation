#ifndef MSL_CTYPE_H
#define MSL_CTYPE_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Names in this block are guesses
#define __CTYPE_ALPHA (1 << 0)
#define __CTYPE_BLANK (1 << 1)
#define __CTYPE_CNTRL (1 << 2)
#define __CTYPE_DIGIT (1 << 3)
#define __CTYPE_GRAPH (1 << 4)
#define __CTYPE_LOWER (1 << 5)
#define __CTYPE_PRINT (1 << 6)
#define __CTYPE_PUNCT (1 << 7)
#define __CTYPE_SPACE (1 << 8)
#define __CTYPE_UPPER (1 << 9)
#define __CTYPE_XDIGIT (1 << 10)

typedef struct __CMap {
    char name[8];                                 // at 0x0
    const u16* ctype_table;                       // at 0x8
    const u8* to_upper_table;                     // at 0xC
    const u8* to_lower_table;                     // at 0x10
    const u16* wctype_table;                      // at 0x14
    const wchar_t* to_wupper_table;               // at 0x18
    const wchar_t* to_wlower_table;               // at 0x1C
    int (*mbtowc)(wchar_t*, const char*, size_t); // at 0x20
    int (*wctomb)(char*, wchar_t);                // at 0x24
} __CMap;

typedef struct __CColl {
    char name[8];     // at 0x0
    int first_char;   // at 0x8
    int UNK_0xC;      // at 0xC
    int UNK_0x10;     // at 0x10
    const u16* table; // at 0x14
    int UNK_0x18;     // at 0x18
} __CColl;

typedef struct __CMon {
    char name[8];            // at 0x0
    char* mon_decimal_point; // at 0x8
    char* mon_thousands_sep; // at 0xC
    char* mon_grouping;      // at 0x10
    char* positive_sign;     // at 0x14
    char* negative_sign;     // at 0x18
    char* currency_symbol;   // at 0x1C
    char frac_digits;        // at 0x20
    char p_cs_precedes;      // at 0x21
    char p_sep_by_space;     // at 0x22
    char n_cs_precedes;      // at 0x23
    char n_sep_by_space;     // at 0x24
    char p_sign_posn;        // at 0x25
    char n_sign_posn;        // at 0x26
    char* int_curr_symbol;   // at 0x28
    char int_frac_digits;    // at 0x2C
    char int_p_cs_precedes;  // at 0x2D
    char int_n_cs_precedes;  // at 0x2E
    char int_p_sep_by_space; // at 0x2F
    char int_n_sep_by_space; // at 0x30
    char int_p_sign_posn;    // at 0x31
    char int_n_sign_posn;    // at 0x32
} __CMon;

typedef struct __CNum {
    char name[8];        // at 0x0
    char* decimal_point; // at 0x8
    char* thousands_sep; // at 0xC
    char* grouping;      // at 0x10
    int UNK_0x14;        // at 0x14
} __CNum;

typedef struct __CTime {
    char name[8];           // at 0x0
    char* am_pm;            // at 0x8
    char* date_time_format; // at 0xC
    char* time_12h_format;  // at 0x10
    char* date_format;      // at 0x14
    char* time_format;      // at 0x18
    char* day_names;        // at 0x1C
    char* month_names;      // at 0x20
    char* time_zone;        // at 0x24
} __CTime;

typedef struct __Locale {
    struct __Locale* next; // at 0x0
    char name[0x30];       // at 0x4
    __CColl* coll;         // at 0x34
    __CMap* cmap;          // at 0x38
    __CMon* mon;           // at 0x3C
    __CNum* num;           // at 0x40
    __CTime* time;         // at 0x44
} __Locale;

extern const u16 __ctype_mapC[256];
extern const u8 __lower_mapC[256];
extern const u8 __upper_mapC[256];

extern const u16 __wctype_mapC[256];
extern const wchar_t __wlower_mapC[256];
extern const wchar_t __wupper_mapC[256];

extern __Locale _current_locale;

inline int isalpha(int x) {
    return (x < 0 || x >= 256)
               ? 0
               : (&_current_locale)->cmap->ctype_table[x] & __CTYPE_ALPHA;
}

inline int isdigit(int x) {
    return (x < 0 || x >= 256)
               ? 0
               : (&_current_locale)->cmap->ctype_table[x] & __CTYPE_DIGIT;
}

inline int isspace(int x) {
    return (x < 0 || x >= 256)
               ? 0
               : (&_current_locale)->cmap->ctype_table[x] & __CTYPE_SPACE;
}

inline int isupper(int x) {
    return (x < 0 || x >= 256)
               ? 0
               : (&_current_locale)->cmap->ctype_table[x] & __CTYPE_UPPER;
}

inline int isxdigit(int x) {
    return (x < 0 || x >= 256)
               ? 0
               : (&_current_locale)->cmap->ctype_table[x] & __CTYPE_XDIGIT;
}

inline int iswdigit(wchar_t x) {
    return x >= 256
               ? 0
               : (&_current_locale)->cmap->wctype_table[x] & __CTYPE_DIGIT;
}

inline int iswupper(wchar_t x) {
    return x >= 256
               ? 0
               : (&_current_locale)->cmap->wctype_table[x] & __CTYPE_UPPER;
}

inline int tolower(int x) {
    return (x < 0 || x >= 256)
               ? x
               : (int)(&_current_locale)->cmap->to_lower_table[x];
}

inline int toupper(int x) {
    return (x < 0 || x >= 256)
               ? x
               : (int)(&_current_locale)->cmap->to_upper_table[x];
}

#ifdef __cplusplus
}
#endif
#endif
