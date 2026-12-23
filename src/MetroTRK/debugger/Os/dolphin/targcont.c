#include <MetroTRK.h>

DSError TRKTargetContinue(void) {
    TRKTargetSetStopped(FALSE);
    UnreserveEXI2Port();
    TRKSwapAndGo();
    ReserveEXI2Port();
    return kNoError;
}
