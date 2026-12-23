#ifndef RVL_SDK_BTE_RVL_UUSB_PPC_H
#define RVL_SDK_BTE_RVL_UUSB_PPC_H
#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

// Endpoints of the Bluetooth controller (guessed names)
typedef enum {
    UUSB_EP_CTRL = 0, // HCI commands
    UUSB_EP_BULK = 2, // ACL data
    UUSB_EP_SCO = 3,  // voice data, not supported
} UUSBEndpoint;

// Events for the user of the USB transport (guessed names)
typedef enum {
    UUSB_EVT_NONE = 0,
    UUSB_EVT_CLOSED = 4,
} UUSBEvent;

// Settings for UUSB_Register. Only the fields that the game sets are known, and
// the names are guessed.
typedef struct UUSBReg {
    u32 WORD_0x0;
    u16 vid;    // at 0x4
    u16 pid;    // at 0x6
    u16 taskId; // at 0x8
    u8 BYTE_0xA;
    u8 BYTE_0xB;
} UUSBReg;

typedef void (*UUSBCallback)(u8 event, s8 status);

// Not zero while the start of the stack has to wait for the USB transport
extern int wait4hci;

u32 __ntd_get_allocated_mem_size(void);

void UUSB_Register(UUSBReg* reg);
void UUSB_Open(UUSBReg* reg, UUSBCallback callback);
u16 UUSB_Read(u8 endpoint, u8* data, u16 length);
u16 UUSB_Write(u8 endpoint, u8* data, u16 length, void* msg);
void UUSB_Close(void);
void UUSB_Unregister(void);

#ifdef __cplusplus
}
#endif
#endif
