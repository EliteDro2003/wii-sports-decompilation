#ifndef RVL_SDK_GX_HARDWARE_PE_H
#define RVL_SDK_GX_HARDWARE_PE_H
#include <types.h>

#include <revolution/GX/GXTypes.h>

#ifdef __cplusplus
extern "C" {
#endif

// clang-format off

/******************************************************************************
 *
 *
 * GX Pixel Engine (PE)
 *
 *
 *****************************************************************************/

/**
 * Memory-mapped PE registers (halfword index from __peReg)
 *
 * ZMODE, BLENDMODE and DSTALPHA have the layout of the BP register with the
 * same name.
 */
typedef enum {
    GX_PE_MMIO_ZMODE = 0,
    GX_PE_MMIO_BLENDMODE = 1,
    GX_PE_MMIO_DSTALPHA = 2,
    GX_PE_MMIO_ALPHAMODE = 3,
    GX_PE_MMIO_ALPHAREAD = 4,
    GX_PE_MMIO_INTSTATUS = 5,
    GX_PE_MMIO_TOKEN = 7,
} GX_PE_MMIO;

/**
 * Memory-mapped memory interface registers (halfword index from __memReg)
 */
typedef enum {
    GX_MEM_MMIO_COUNTER_HI = 39,
    GX_MEM_MMIO_COUNTER_LO = 40,
} GX_MEM_MMIO;

/******************************************************************************
 * PE register 0x8 - AlphaRead
 *****************************************************************************/
// MODE [30:31] (2)
        /* start bit  */ #define GX_PE_ALPHAREAD_MODE_B 30
        /* end bit    */ #define GX_PE_ALPHAREAD_MODE_E 31
        /* bit size   */ #define GX_PE_ALPHAREAD_MODE_SZ 2

        /* raw mask   */ #define GX_PE_ALPHAREAD_MODE_MASK (((1 << 2) - 1) << (31 - 31))
        /* local mask */ #define GX_PE_ALPHAREAD_MODE_LMASK ((1 << 2) - 1)
        /* bit shift  */ #define GX_PE_ALPHAREAD_MODE_SHIFT 0

        /* get value  */ #define GX_PE_GET_ALPHAREAD_MODE(reg) GX_BITGET((reg), 30, 2)
        /* set value  */ #define GX_PE_SET_ALPHAREAD_MODE(reg, x) ((reg) = GX_BITSET((reg), 30, 2, x))


/******************************************************************************
 * PE register 0xA - IntStatus
 *****************************************************************************/
// Written as whole bits
#define GX_PE_INTSTATUS_TOKEN_ENABLE (1 << 0)
#define GX_PE_INTSTATUS_FINISH_ENABLE (1 << 1)
#define GX_PE_INTSTATUS_TOKEN (1 << 2)
#define GX_PE_INTSTATUS_FINISH (1 << 3)

// clang-format on

#ifdef __cplusplus
}
#endif
#endif
