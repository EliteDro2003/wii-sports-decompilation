#include <MetroTRK.h>

size_t TRK_strlen(const char* str) {
    const u8* p = (const u8*)str - 1;
    size_t len = -1;

    do {
        len++;
    } while (*++p != '\0');

    return len;
}
