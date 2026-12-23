#ifndef METROTRK_DEBUGGER_OS_DOLPHIN_DOLPHIN_TRK_GLUE_H
#define METROTRK_DEBUGGER_OS_DOLPHIN_DOLPHIN_TRK_GLUE_H
#include <types.h>

#include <MetroTRK/debugger/Portable/UART.h>
#include <MetroTRK/debugger/Portable/dserror.h>

#include <revolution/OS.h>
#ifdef __cplusplus
extern "C" {
#endif

void TRKEXICallBack(s16 intr, OSContext* ctx);
int InitMetroTRKCommTable(int hardware);
DSError TRKInitializeIntDrivenUART(u32 baudRate, u32 stopBits, u32 parity,
                                   volatile u8** pendingFlag);
void EnableEXI2Interrupts(void);
int TRKPollUART(void);
UARTError TRKReadUARTN(void* dst, size_t n);
UARTError TRKWriteUARTN(const void* src, size_t n);
void ReserveEXI2Port(void);
void UnreserveEXI2Port(void);
void TRK_board_display(const char* str);
void InitializeProgramEndTrap(void);
void TRKUARTInterruptHandler(void);
void TRKLoadContext(OSContext* ctx, u32 exception);

#ifdef __cplusplus
}
#endif
#endif
