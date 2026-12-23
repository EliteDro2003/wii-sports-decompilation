#include <revolution/IPC.h>
#include <revolution/OS.h>
#include <revolution/VI.h>

// When this is 0, the data line is inverted and nothing is acknowledged
static volatile u32 __i2c_ident_flag = 1;
static u32 __i2c_ident_first = 0;

// The names of the inline functions in this file are guesses.

static inline void __WritePin(u32 id, u32 pin, u32 level) {
    if (level) {
        IPC_HW_REGS[id] = IPC_HW_REGS[id] & ~pin | pin;
    } else {
        IPC_HW_REGS[id] = IPC_HW_REGS[id] & ~pin;
    }
}

static inline void __SetSCL(u32 level) {
    __WritePin(IPC_GPIO1BOUT, GPIO_AVE_SCL, level);
}

static inline void __WriteSDA(u32 level) {
    __WritePin(IPC_GPIO1BOUT, GPIO_AVE_SDA, level);
}

static inline void __SetSDA(u32 level) {
    if (level) {
        if (__i2c_ident_flag == 0) {
            __WriteSDA(0);
        } else {
            __WriteSDA(1);
        }
    } else {
        if (__i2c_ident_flag == 0) {
            __WriteSDA(1);
        } else {
            __WriteSDA(0);
        }
    }
}

static inline void __SetSDADirection(u32 output) {
    IPC_HW_REGS[IPC_GPIO1BDIR] = IPC_HW_REGS[IPC_GPIO1BDIR] & ~GPIO_AVE_SDA |
                                 output * GPIO_AVE_SDA | GPIO_AVE_SCL;
}

static inline u32 __GetSDA(void) {
    return IPC_HW_REGS[IPC_GPIO1BIN] >> 15 & 1;
}

void WaitMicroTime(s32 usec) {
    OSTime start = __OSGetSystemTime();

    while (OS_TICKS_TO_USEC(__OSGetSystemTime() - start) < usec) {
        ;
    }
}

BOOL sendSlaveAddr(u8 slaveAddr) {
    s32 i;

    __SetSDA(0);
    WaitMicroTime(2);
    __SetSCL(0);

    for (i = 0; i < 8; i++) {
        __SetSDA(slaveAddr & 0x80);
        WaitMicroTime(2);
        __SetSCL(1);
        WaitMicroTime(2);
        __SetSCL(0);
        slaveAddr <<= 1;
    }

    __SetSDADirection(0);
    WaitMicroTime(2);
    __SetSCL(1);
    WaitMicroTime(2);

    if (__i2c_ident_flag == 1 && __GetSDA() != 0) {
        return FALSE;
    }

    __SetSDA(0);
    __SetSDADirection(1);
    __SetSCL(0);

    return TRUE;
}

BOOL __VISendI2CData(u8 slaveAddr, const u8* data, s32 size) {
    BOOL enabled;
    s32 i;
    u8 byte;

    if (__i2c_ident_first == 0) {
        __i2c_ident_flag = 1;
        __i2c_ident_first = 1;
    }

    enabled = OSDisableInterrupts();

    __SetSDADirection(1);
    __SetSCL(1);
    __SetSDA(1);
    WaitMicroTime(2);
    WaitMicroTime(2);

    if (!sendSlaveAddr(slaveAddr)) {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    __SetSDADirection(1);

    for (; size != 0; size--) {
        byte = *data++;

        for (i = 0; i < 8; i++) {
            __SetSDA(byte & 0x80);
            WaitMicroTime(2);
            __SetSCL(1);
            WaitMicroTime(2);
            __SetSCL(0);
            byte <<= 1;
        }

        __SetSDADirection(0);
        WaitMicroTime(2);
        __SetSCL(1);
        WaitMicroTime(2);

        if (__i2c_ident_flag == 1 && __GetSDA() != 0) {
            OSRestoreInterrupts(enabled);
            return FALSE;
        }

        __SetSDA(0);
        __SetSDADirection(1);
        __SetSCL(0);
    }

    __SetSDADirection(1);
    __SetSDA(0);
    WaitMicroTime(2);
    __SetSCL(1);
    WaitMicroTime(2);
    __SetSDA(1);

    OSRestoreInterrupts(enabled);
    return TRUE;
}
