#ifndef RVL_SDK_VI_VI3IN1_H
#define RVL_SDK_VI_VI3IN1_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Video encoder settings to send again (guessed names)
typedef enum {
    VDAC_CHANGED_CGMS = (1 << 0),
    VDAC_CHANGED_WSS = (1 << 1),
    VDAC_CHANGED_CLOSED_CAPTION = (1 << 2),
    VDAC_CHANGED_MACROVISION = (1 << 3),
    VDAC_CHANGED_GAMMA = (1 << 4),
    VDAC_CHANGED_TRAP_FILTER = (1 << 5),
    VDAC_CHANGED_RGB_OVERDRIVE = (1 << 6),
    VDAC_CHANGED_RGB_MODE = (1 << 7),
} VIVdacChanged;

extern volatile u32 Vdac_Flag_Changed;

void __VISetYUVSEL(u8 dtvStatus);
void __VISetFilter4EURGB60(u8 enable);
void __VISetCGMS(void);
void __VISetWSS(void);
void __VISetClosedCaption(void);
void __VISetMacrovision(void);
void __VISetGamma(void);
void __VISetTrapFilter(void);
void __VISetRGBOverDrive(void);
void VISetRGBModeImm(void);
void __VISetRGBModeImm(void);

void __VISetRevolutionModeSimple(void);

#ifdef __cplusplus
}
#endif
#endif
