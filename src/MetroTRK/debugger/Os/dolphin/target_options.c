#include <MetroTRK.h>

u8 bUseSerialIO;

void SetUseSerialIO(u8 use) {
    bUseSerialIO = use;
}

u8 GetUseSerialIO(void) {
    return bUseSerialIO;
}
