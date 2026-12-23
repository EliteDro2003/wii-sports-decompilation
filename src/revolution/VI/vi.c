#include <revolution/DVD.h>
#include <revolution/OS.h>
#include <revolution/SC.h>
#include <revolution/SI.h>
#include <revolution/VI.h>

// Width of the picture that the encoder sends out
#define VI_MAX_WIDTH 720

// Number of devices that can keep the screen from dimming (guessed name)
#define VI_DIM_DEV_MAX 10

// Bit of a register in the masks of changed registers
#define VI_REG_BIT(index) (1LL << (63 - (index)))

// Time in frames until the screen is dimmed or the disc motor is stopped
#define VI_MINUTES_50HZ(x) ((x) * 60 * 50)
#define VI_MINUTES_60HZ(x) ((x) * 60 * 60)

// The timing members are named after the register fields they are written to.
typedef struct VITiming {
    u8 equ;        // at 0x0
    u16 acv;       // at 0x2
    u16 prbOdd;    // at 0x4
    u16 prbEven;   // at 0x6
    u16 psbOdd;    // at 0x8
    u16 psbEven;   // at 0xA
    u8 bs1;        // at 0xC
    u8 bs2;        // at 0xD
    u8 bs3;        // at 0xE
    u8 bs4;        // at 0xF
    u16 be1;       // at 0x10
    u16 be2;       // at 0x12
    u16 be3;       // at 0x14
    u16 be4;       // at 0x16
    u16 numLines;  // at 0x18
    u16 hlw;       // at 0x1A
    u8 hsy;        // at 0x1C
    u8 hcs;        // at 0x1D
    u8 hce;        // at 0x1E
    u8 hbe;        // at 0x1F
    u16 hbs;       // at 0x20
    u8 borderHbe;  // at 0x22
    u16 borderHbs; // at 0x24
} VITiming;

typedef struct VIPosition {
    u16 dispPosX;        // at 0x0
    u16 dispPosY;        // at 0x2
    u16 dispSizeX;       // at 0x4
    u16 dispSizeY;       // at 0x6
    u16 adjDispPosX;     // at 0x8
    u16 adjDispPosY;     // at 0xA
    u16 adjDispSizeY;    // at 0xC
    u16 adjPanPosY;      // at 0xE
    u16 adjPanSizeY;     // at 0x10
    u16 fbSizeX;         // at 0x12
    u16 fbSizeY;         // at 0x14
    u16 panPosX;         // at 0x16
    u16 panPosY;         // at 0x18
    u16 panSizeX;        // at 0x1A
    u16 panSizeY;        // at 0x1C
    u32 xfbMode;         // at 0x20
    u32 scanMode;        // at 0x24
    u32 tvFormat;        // at 0x28
    u8 wordPerLine;      // at 0x2C
    u8 stride;           // at 0x2D
    u8 readWidth;        // at 0x2E
    u32 bufAddr;         // at 0x30
    u32 topAddr;         // at 0x34
    u32 bottomAddr;      // at 0x38
    u8 offsetX;          // at 0x3C
    BOOL black;          // at 0x40
    BOOL threeD;         // at 0x44
    u32 rightBufAddr;    // at 0x48
    u32 rightTopAddr;    // at 0x4C
    u32 rightBottomAddr; // at 0x50
    VITiming* timing;    // at 0x54
} VIPosition;

static BOOL OnShutdown(BOOL final, u32 event);

const char* __VIVersion =
    "<< RVL_SDK - VI \trelease build: Nov 30 2006 03:31:49 (0x4199_60831) >>";

static VITiming timing[11] = {
    {6, 240, 24, 25, 3, 2, 12, 13, 12, 13, 520, 519, 520, 519,
     525, 429, 64, 71, 105, 162, 373, 122, 412},
    {6, 240, 24, 24, 4, 4, 12, 12, 12, 12, 520, 520, 520, 520,
     526, 429, 64, 71, 105, 162, 373, 122, 412},
    {5, 287, 35, 36, 1, 0, 13, 12, 11, 10, 619, 618, 617, 620,
     625, 432, 64, 75, 106, 172, 380, 133, 420},
    {5, 287, 33, 33, 2, 2, 13, 11, 13, 11, 619, 621, 619, 621,
     624, 432, 64, 75, 106, 172, 380, 133, 420},
    {6, 240, 24, 25, 3, 2, 16, 15, 14, 13, 518, 517, 516, 519,
     525, 429, 64, 78, 112, 162, 373, 122, 412},
    {6, 240, 24, 24, 4, 4, 16, 14, 16, 14, 518, 520, 518, 520,
     526, 429, 64, 78, 112, 162, 373, 122, 412},
    {12, 480, 48, 48, 6, 6, 24, 24, 24, 24, 1038, 1038, 1038, 1038,
     1050, 429, 64, 71, 105, 162, 373, 122, 412},
    {12, 480, 44, 44, 10, 10, 24, 24, 24, 24, 1038, 1038, 1038, 1038,
     1050, 429, 64, 71, 105, 168, 379, 122, 412},
    {6, 241, 24, 25, 1, 0, 12, 13, 12, 13, 520, 519, 520, 519,
     525, 429, 64, 71, 105, 159, 370, 122, 412},
    {12, 480, 48, 48, 6, 6, 24, 24, 24, 24, 1038, 1038, 1038, 1038,
     1050, 429, 64, 71, 105, 180, 391, 122, 412},
    {10, 576, 62, 62, 6, 6, 20, 20, 20, 20, 1240, 1240, 1240, 1240,
     1250, 432, 64, 75, 106, 172, 380, 122, 412}};

static u16 taps[25] = {
    496, 476, 430, 372, 297, 219, 142, 70, 12, 226,
    203, 192, 196, 207, 222, 236, 252, 8, 15, 19,
    19, 15, 12, 8, 1,};

static volatile u32 retraceCount;
static volatile u32 flushFlag;
static volatile u32 flushFlag3in1;
static volatile BOOL __VIDimmingFlag_Enable;
static volatile BOOL __VIDVDStopFlag_Enable;
static volatile u32 g_current_time_to_dim;
static volatile BOOL __VIDimmingFlag_RF_IDLE;
static volatile BOOL __VIDimmingFlag_SI_IDLE;
static volatile BOOL __VIDimmingFlag_DEV_IDLE[VI_DIM_DEV_MAX];
static OSThreadQueue retraceQueue;
static VIRetraceCallback PreCB;
static VIRetraceCallback PostCB;
static u32 encoderType;
static VITiming* CurrTiming;
static u32 CurrTvMode;
static u32 NextBufAddr;
static u32 CurrBufAddr;
static VIPosition HorVer;
static u16 regs[60];
static u16 shdwRegs[60];

static BOOL IsInitialized = FALSE;
static volatile u32 vsync_timing_err_cnt = 0;
static volatile u32 vsync_timing_test_flag = 0;
static volatile BOOL __VIDimming_All_Clear = FALSE;
static volatile u32 THD_TIME_TO_DIMMING = 0;
static volatile u32 NEW_TIME_TO_DIMMING = 0;
static volatile u32 THD_TIME_TO_DVD_STOP = 0;
static volatile u32 _gIdleCount_dimming = 0;
static volatile u32 _gIdleCount_dvd = 0;
static volatile u32 __VIDimmingState = 0;
static VIPositionCallback PositionCallback = NULL;
static s16 displayOffsetH = 0;
static s16 displayOffsetV = 0;
static volatile u32 changeMode = 0;
static volatile u64 changed = 0;
static volatile u32 shdwChangeMode = 0;
static volatile u64 shdwChanged = 0;
static u32 FBSet = 0;
static VITiming* timingExtra = NULL;

static OSShutdownFunctionInfo ShutdownFunctionInfo = {OnShutdown, 127};

// The names of the static inline functions in this file are guesses. The member
// names of VIPosition and VITiming are guesses too.

static inline u32 CountLeadingZeros64(u64 bits) {
    u32 hi = bits >> 32;
    u32 lo = bits & 0xFFFFFFFF;
    s32 count = __cntlzw(hi);

    if (count < 32) {
        return count;
    }

    return __cntlzw(lo) + 32;
}

static BOOL OnShutdown(BOOL final, u32 event) {
    static BOOL first = TRUE;
    static u32 count = 0;

    BOOL result;

    if (!final) {
        switch (event) {
        case OS_SD_EVENT_1:
        case OS_SD_EVENT_SHUTDOWN:
        case OS_SD_EVENT_3: {
            if (first) {
                VISetRGBModeImm();
                VIFlush();
                count = retraceCount;
                first = FALSE;
                result = FALSE;
            } else if (count == retraceCount) {
                result = FALSE;
            } else {
                result = TRUE;
            }
            break;
        }

        case OS_SD_EVENT_FATAL:
        case OS_SD_EVENT_RESTART:
        case OS_SD_EVENT_RETURN_TO_MENU:
        case 6: { // Unknown event
            result = TRUE;
            break;
        }
        }
    } else {
        result = TRUE;
    }

    return result;
}

static inline void GetDisplayPosition(u32* h, u32* v) {
    u32 currH;
    u32 lastV;
    u32 currV;

    currV = VI_HW_REGS[VI_DPV] & 0x7FF;

    do {
        lastV = currV;
        currH = VI_HW_REGS[VI_DPH] & 0x7FF;
        currV = VI_HW_REGS[VI_DPV] & 0x7FF;
    } while (lastV != currV);

    *h = currH;
    *v = currV;
}

static inline u32 GetCurrentHalfLine(void) {
    u32 h;
    u32 v;

    GetDisplayPosition(&h, &v);
    return ((v - 1) << 1) + (h - 1) / CurrTiming->hlw;
}

static inline BOOL IsFirstField(void) {
    return GetCurrentHalfLine() < CurrTiming->numLines ? TRUE : FALSE;
}

static inline BOOL WriteShadowRegs(void) {
    u32 index;

    if (shdwChangeMode != 1 || IsFirstField()) {
        while (shdwChanged != 0) {
            index = CountLeadingZeros64(shdwChanged);
            VI_HW_REGS[index] = shdwRegs[index];
            shdwChanged &= ~VI_REG_BIT(index);
        }

        shdwChangeMode = 0;
        CurrTiming = HorVer.timing;
        CurrTvMode = HorVer.tvFormat;
        CurrBufAddr = NextBufAddr;
        return TRUE;
    }

    return FALSE;
}

static inline u32 GetCurrentVLine(void) {
    u32 h;
    u32 v;

    GetDisplayPosition(&h, &v);
    return v;
}

static inline void CheckVsyncTiming(void) {
    u32 v;

    if (vsync_timing_test_flag) {
        v = GetCurrentVLine();

        if (v != 1 && v != CurrTiming->numLines / 2 + 1) {
            vsync_timing_err_cnt++;
        }
    }
}

static inline void SetNewDimmingTime(u32 tvFormat) {
    switch (tvFormat) {
    case VI_TVFORMAT_PAL: {
        switch (g_current_time_to_dim) {
        case 1: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_50HZ(10);
            break;
        }

        case 2: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_50HZ(15);
            break;
        }

        default: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_50HZ(5);
            break;
        }
        }
        break;
    }

    default: {
        switch (g_current_time_to_dim) {
        case 1: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_60HZ(10);
            break;
        }

        case 2: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_60HZ(15);
            break;
        }

        default: {
            NEW_TIME_TO_DIMMING = VI_MINUTES_60HZ(5);
            break;
        }
        }
        break;
    }
    }
}

void __VIRetraceHandler(s16 intr, OSContext* ctx) {
    static u32 old_dtvStatus = 999;
    static u32 old_tvtype = 999;
    static BOOL __VIDimmingFlag_Enable_old = TRUE;
    static BOOL __VIDVDStopFlag_Enable_old = TRUE;
    static BOOL DimmingON_Pending = FALSE;
    static BOOL DimmingOFF_Pending = FALSE;

    OSContext tempCtx;
    s16 x, y;
    u32 h, v;
    u32 dtvStatus;
    u32 tvType;
    u32 bit;
    s32 i;
    u16 reg;
    u32 status = 0;

    reg = VI_HW_REGS[VI_DI0_H];
    if (reg & VI_DI_INT) {
        VI_HW_REGS[VI_DI0_H] = reg & ~VI_DI_INT;
        status |= 1;
    }

    reg = VI_HW_REGS[VI_DI1_H];
    if (reg & VI_DI_INT) {
        VI_HW_REGS[VI_DI1_H] = reg & ~VI_DI_INT;
        status |= 2;
    }

    reg = VI_HW_REGS[VI_DI2_H];
    if (reg & VI_DI_INT) {
        VI_HW_REGS[VI_DI2_H] = reg & ~VI_DI_INT;
        status |= 4;
    }

    reg = VI_HW_REGS[VI_DI3_H];
    if (reg & VI_DI_INT) {
        VI_HW_REGS[VI_DI3_H] = reg & ~VI_DI_INT;
        status |= 8;
    }

    reg = VI_HW_REGS[VI_DI3_H];

    if (status & 4 || status & 8) {
        OSClearContext(&tempCtx);
        OSSetCurrentContext(&tempCtx);

        if (PositionCallback != NULL) {
            GetDisplayPosition(&h, &v);
            __VIDisplayPositionToXY(h, v, &x, &y);
            PositionCallback(x, y);
        }

        OSClearContext(&tempCtx);
        OSSetCurrentContext(ctx);
        return;
    }

    retraceCount++;

    OSClearContext(&tempCtx);
    OSSetCurrentContext(&tempCtx);

    if (PreCB != NULL) {
        PreCB(retraceCount);
    }

    CheckVsyncTiming();

    if (flushFlag) {
        if (WriteShadowRegs()) {
            flushFlag = FALSE;
            SIRefreshSamplingRate();
        }
    }

    dtvStatus = VIGetDTVStatus();
    if (dtvStatus != old_dtvStatus) {
        __VISetYUVSEL(dtvStatus);
    }
    old_dtvStatus = dtvStatus;

    tvType = VIGetTvFormat();
    if (tvType != old_tvtype) {
        if (tvType == VI_TVFORMAT_EURGB60) {
            __VISetFilter4EURGB60(TRUE);
        } else {
            __VISetFilter4EURGB60(FALSE);
        }

        switch (tvType) {
        case VI_TVFORMAT_PAL: {
            SetNewDimmingTime(VI_TVFORMAT_PAL);
            THD_TIME_TO_DVD_STOP = VI_MINUTES_50HZ(30);
            break;
        }

        default: {
            SetNewDimmingTime(VI_TVFORMAT_NTSC);
            THD_TIME_TO_DVD_STOP = VI_MINUTES_60HZ(30);
            break;
        }
        }

        _gIdleCount_dimming = 0;
        _gIdleCount_dvd = 0;
    }
    old_tvtype = tvType;

    if (flushFlag3in1) {
        while (Vdac_Flag_Changed != 0) {
            bit = 1 << (31 - __cntlzw(Vdac_Flag_Changed));

            switch (bit) {
            case VDAC_CHANGED_CGMS: {
                __VISetCGMS();
                break;
            }

            case VDAC_CHANGED_WSS: {
                __VISetWSS();
                break;
            }

            case VDAC_CHANGED_CLOSED_CAPTION: {
                __VISetClosedCaption();
                break;
            }

            case VDAC_CHANGED_MACROVISION: {
                __VISetMacrovision();
                break;
            }

            case VDAC_CHANGED_GAMMA: {
                __VISetGamma();
                break;
            }

            case VDAC_CHANGED_TRAP_FILTER: {
                __VISetTrapFilter();
                break;
            }

            case VDAC_CHANGED_RGB_OVERDRIVE: {
                __VISetRGBOverDrive();
                break;
            }

            case VDAC_CHANGED_RGB_MODE: {
                __VISetRGBModeImm();
                break;
            }
            }

            Vdac_Flag_Changed &= ~bit;
        }

        flushFlag3in1 = FALSE;
    }

    if (PostCB != NULL) {
        OSClearContext(&tempCtx);
        PostCB(retraceCount);
    }

    OSWakeupThread(&retraceQueue);
    OSClearContext(&tempCtx);
    OSSetCurrentContext(ctx);

    if (__VIDimming_All_Clear == TRUE) {
        if (__OSSetVIForceDimming(0, 0, 0) == 1) {
            __VIDimming_All_Clear = FALSE;
            _gIdleCount_dimming = 0;
        }
    }

    for (i = 0; i < VI_DIM_DEV_MAX; i++) {
        if (!__VIDimmingFlag_DEV_IDLE[i]) {
            __VIDimmingFlag_DEV_IDLE[0] = FALSE;
            break;
        }
    }

    if (__VIDimmingFlag_RF_IDLE && __VIDimmingFlag_SI_IDLE &&
        __VIDimmingFlag_DEV_IDLE[0]) {
        if (__VIDimmingFlag_Enable == TRUE &&
            _gIdleCount_dimming < 0xFFFFFFFF) {
            _gIdleCount_dimming++;
        }

        if (__VIDVDStopFlag_Enable == TRUE && _gIdleCount_dvd < 0xFFFFFFFF) {
            _gIdleCount_dvd++;
        }
    } else {
        if (_gIdleCount_dimming >= THD_TIME_TO_DIMMING) {
            DimmingOFF_Pending = TRUE;
        }

        if (_gIdleCount_dvd >= THD_TIME_TO_DVD_STOP) {
            __DVDRestartMotor();
        }

        _gIdleCount_dimming = 0;
        _gIdleCount_dvd = 0;
        THD_TIME_TO_DIMMING = NEW_TIME_TO_DIMMING;
    }

    if (__VIDimmingFlag_Enable_old != __VIDimmingFlag_Enable) {
        if (!__VIDimmingFlag_Enable &&
            _gIdleCount_dimming >= THD_TIME_TO_DIMMING) {
            DimmingOFF_Pending = TRUE;
        }

        _gIdleCount_dimming = 0;
        THD_TIME_TO_DIMMING = NEW_TIME_TO_DIMMING;
    }

    if (_gIdleCount_dimming == THD_TIME_TO_DIMMING) {
        DimmingON_Pending = TRUE;
    }

    if (DimmingOFF_Pending) {
        if (__OSSetVIForceDimming(0, 2, 2) == 1) {
            DimmingOFF_Pending = FALSE;
            __VIDimmingState = 0;
        }
    }

    if (DimmingON_Pending) {
        if (__OSSetVIForceDimming(1, 2, 2) == 1) {
            DimmingON_Pending = FALSE;
            __VIDimmingState = 1;
        }
    }

    if (__VIDVDStopFlag_Enable_old != __VIDVDStopFlag_Enable) {
        if (!__VIDVDStopFlag_Enable &&
            _gIdleCount_dvd >= THD_TIME_TO_DVD_STOP) {
            __DVDRestartMotor();
        }

        _gIdleCount_dvd = 0;
    }

    if (_gIdleCount_dvd == THD_TIME_TO_DVD_STOP) {
        __DVDStopMotorAsync(&__DVDStopMotorCommandBlock, NULL);
    }

    __VIDimmingFlag_RF_IDLE = TRUE;
    __VIDimmingFlag_SI_IDLE = TRUE;

    for (i = 0; i < VI_DIM_DEV_MAX; i++) {
        __VIDimmingFlag_DEV_IDLE[i] = TRUE;
    }

    __VIDimmingFlag_Enable_old = __VIDimmingFlag_Enable;
    __VIDVDStopFlag_Enable_old = __VIDVDStopFlag_Enable;

    if (NEW_TIME_TO_DIMMING > _gIdleCount_dimming && __VIDimmingState == 0) {
        THD_TIME_TO_DIMMING = NEW_TIME_TO_DIMMING;
    }
}

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback callback) {
    VIRetraceCallback currCB = PreCB;
    BOOL enabled = OSDisableInterrupts();
    PreCB = callback;
    OSRestoreInterrupts(enabled);
    return currCB;
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback) {
    VIRetraceCallback currCB = PostCB;
    BOOL enabled = OSDisableInterrupts();
    PostCB = callback;
    OSRestoreInterrupts(enabled);
    return currCB;
}

static VITiming* getTiming(u32 mode) {
    switch (mode) {
    case VI_TVMODE_NTSC_INT: {
        return &timing[0];
    }

    case VI_TVMODE_NTSC_DS: {
        return &timing[1];
    }

    case VI_TVMODE_PAL_INT: {
        return &timing[2];
    }

    case VI_TVMODE_PAL_DS: {
        return &timing[3];
    }

    case VI_TVMODE_EURGB60_INT: {
        return &timing[0];
    }

    case VI_TVMODE_EURGB60_DS: {
        return &timing[1];
    }

    case VI_TVMODE_MPAL_INT: {
        return &timing[4];
    }

    case VI_TVMODE_MPAL_DS: {
        return &timing[5];
    }

    case VI_TVMODE_NTSC_PROG:
    case VI_TVMODE_MPAL_PROG:
    case VI_TVMODE_EURGB60_PROG: {
        return &timing[6];
    }

    case VI_TVMODE_NTSC_3D: {
        return &timing[7];
    }

    case VI_TVMODE_DEBUG_PAL_INT: {
        return &timing[2];
    }

    case VI_TVMODE_DEBUG_PAL_DS: {
        return &timing[3];
    }

    case VI_TVMODE_6_INT: {
        return &timing[8];
    }

    case VI_TVMODE_6_PROG: {
        return &timing[9];
    }

    case VI_TVMODE_7_INT:
    case VI_TVMODE_7_DS:
    case VI_TVMODE_7_PROG: {
        return timingExtra;
    }
    }

    return NULL;
}

static inline u32 GetEncoderFormat(u32 tvFormat) {
    switch (tvFormat) {
    case VI_TVFORMAT_PAL:
    case VI_TVFORMAT_MPAL:
    case VI_TVFORMAT_DEBUG: {
        return tvFormat;
    }

    default: {
        return VI_TVFORMAT_NTSC;
    }
    }
}

void __VIInit(u32 mode) {
    VITiming* tm;
    u32 scanMode;
    u32 tvFormat;
    volatile u32 i;
    u16 h;
    u16 v;

    scanMode = VI_TVMODE_SCANMODE(mode);
    tvFormat = VI_TVMODE_FORMAT(mode);
    OS_TV_FORMAT = tvFormat;

    tm = getTiming(mode);

    VI_HW_REGS[VI_DCR] = VI_DCR_RST;
    for (i = 0; i < 1000; i++) {
        ;
    }
    VI_HW_REGS[VI_DCR] = 0;

    VI_HW_REGS[VI_HTR0_L] = tm->hlw;
    VI_HW_REGS[VI_HTR0_H] = tm->hce | tm->hcs << 8;
    VI_HW_REGS[VI_HTR1_L] = tm->hsy | tm->hbe << 7;
    VI_HW_REGS[VI_HTR1_H] = tm->hbs << 1;

    if (encoderType == 0) {
        VI_HW_REGS[VI_HBE] = tm->borderHbe | VI_HBE_BRDR_EN;
        VI_HW_REGS[VI_HBS] = tm->borderHbs;
    }

    VI_HW_REGS[VI_VTR] = tm->equ;
    VI_HW_REGS[VI_VTO_L] = tm->prbOdd + tm->acv * 2 - 2;
    VI_HW_REGS[VI_VTO_H] = tm->psbOdd + 2;
    VI_HW_REGS[VI_VTE_L] = tm->prbEven + tm->acv * 2 - 2;
    VI_HW_REGS[VI_VTE_H] = tm->psbEven + 2;

    VI_HW_REGS[VI_BBEI_L] = tm->bs1 | tm->be1 << 5;
    VI_HW_REGS[VI_BBEI_H] = tm->bs3 | tm->be3 << 5;
    VI_HW_REGS[VI_BBOI_L] = tm->bs2 | tm->be2 << 5;
    VI_HW_REGS[VI_BBOI_H] = tm->bs4 | tm->be4 << 5;

    VI_HW_REGS[VI_HSW] = 40 << 8 | 40;

    VI_HW_REGS[VI_DI1_L] = 1;
    VI_HW_REGS[VI_DI1_H] = VI_DI_ENB | 1;

    v = tm->numLines / 2 + 1;
    h = tm->hlw + 1;
    VI_HW_REGS[VI_DI0_L] = h;
    VI_HW_REGS[VI_DI0_H] = v | VI_DI_ENB;

    tvFormat = GetEncoderFormat(tvFormat);

    if (scanMode <= VI_SCANMODE_DS) {
        VI_HW_REGS[VI_DCR] = tvFormat << 8 | VI_DCR_ENB | (scanMode & 1) << 2;
        VI_HW_REGS[VI_VICLK] = VI_VICLK_27MHZ;
    } else {
        VI_HW_REGS[VI_DCR] = VI_DCR_ENB | VI_DCR_NIN | tvFormat << 8;
        VI_HW_REGS[VI_VICLK] = VI_VICLK_54MHZ;
    }
}

static inline void AdjustPosition(u16 acv) {
    s32 step;
    s32 field;

    HorVer.adjDispPosX = CLAMP(0, VI_MAX_WIDTH - HorVer.dispSizeX,
                               (s16)HorVer.dispPosX + displayOffsetH);

    step = HorVer.xfbMode == VI_XFBMODE_SF ? 2 : 1;
    field = HorVer.dispPosY & 1;

    HorVer.adjDispPosY = MAX((s16)HorVer.dispPosY + displayOffsetV, field);

    HorVer.adjDispSizeY =
        HorVer.dispSizeY +
        MIN((s16)HorVer.dispPosY + displayOffsetV - field, 0) -
        MAX((s16)HorVer.dispPosY + (s16)HorVer.dispSizeY + displayOffsetV -
                ((s16)acv * 2 - field),
            0);

    HorVer.adjPanPosY =
        HorVer.panPosY -
        MIN((s16)HorVer.dispPosY + displayOffsetV - field, 0) / step;

    HorVer.adjPanSizeY =
        HorVer.panSizeY +
        MIN((s16)HorVer.dispPosY + displayOffsetV - field, 0) / step -
        MAX((s16)HorVer.dispPosY + (s16)HorVer.dispSizeY + displayOffsetV -
                ((s16)acv * 2 - field),
            0) /
            step;
}

static inline void ImportAdjustingValues(void) {
    displayOffsetH = SCGetDisplayOffsetH();
    displayOffsetV = 0;
}

static inline BOOL EnableDVDStop(BOOL enable) {
    BOOL old = __VIDVDStopFlag_Enable;
    __VIDVDStopFlag_Enable = enable;
    return old;
}

void VIInit(void) {
    u16 dcr;
    u32 tvFormat;
    u32 reg;

    if (IsInitialized) {
        return;
    }

    OSRegisterVersion(__VIVersion);
    IsInitialized = TRUE;

    if (!(VI_HW_REGS[VI_DCR] & VI_DCR_ENB)) {
        __VIInit(VI_TVMODE_NTSC_INT);
    }

    retraceCount = 0;
    changed = 0;
    shdwChanged = 0;
    changeMode = 0;
    shdwChangeMode = 0;
    flushFlag = FALSE;
    flushFlag3in1 = FALSE;

    VI_HW_REGS[VI_FCT0_L] = taps[0] | (taps[1] & 0x3F) << 10;
    VI_HW_REGS[VI_FCT0_H] = taps[1] >> 6 | taps[2] << 4;
    VI_HW_REGS[VI_FCT1_L] = taps[3] | (taps[4] & 0x3F) << 10;
    VI_HW_REGS[VI_FCT1_H] = taps[4] >> 6 | taps[5] << 4;
    VI_HW_REGS[VI_FCT2_L] = taps[6] | (taps[7] & 0x3F) << 10;
    VI_HW_REGS[VI_FCT2_H] = taps[7] >> 6 | taps[8] << 4;
    VI_HW_REGS[VI_FCT3_L] = taps[9] | taps[10] << 8;
    VI_HW_REGS[VI_FCT3_H] = taps[11] | taps[12] << 8;
    VI_HW_REGS[VI_FCT4_L] = taps[13] | taps[14] << 8;
    VI_HW_REGS[VI_FCT4_H] = taps[15] | taps[16] << 8;
    VI_HW_REGS[VI_FCT5_L] = taps[17] | taps[18] << 8;
    VI_HW_REGS[VI_FCT5_H] = taps[19] | taps[20] << 8;
    VI_HW_REGS[VI_FCT6_L] = taps[21] | taps[22] << 8;
    VI_HW_REGS[VI_FCT6_H] = taps[23] | taps[24] << 8;
    VI_HW_REGS[VI_0x70] = 640;

    ImportAdjustingValues();

    tvFormat = OS_TV_FORMAT;
    dcr = VI_HW_REGS[VI_DCR];

    HorVer.scanMode = VIGetScanMode();
    HorVer.tvFormat = (dcr & VI_DCR_FMT) >> 8;

    if (tvFormat == VI_TVFORMAT_EURGB60 ||
        (tvFormat == VI_TVFORMAT_PAL && HorVer.tvFormat == VI_TVFORMAT_NTSC)) {
        HorVer.tvFormat = VI_TVFORMAT_EURGB60;
    }

    tvFormat = HorVer.tvFormat == VI_TVFORMAT_DEBUG ? VI_TVFORMAT_NTSC
                                                    : HorVer.tvFormat;
    HorVer.timing = getTiming(VI_TVMODE(tvFormat, HorVer.scanMode));

    regs[VI_DCR] = dcr;
    CurrTiming = HorVer.timing;
    CurrTvMode = HorVer.tvFormat;

    HorVer.dispSizeX = 640;
    HorVer.dispSizeY = CurrTiming->acv * 2;
    HorVer.dispPosX = (VI_MAX_WIDTH - HorVer.dispSizeX) / 2;
    HorVer.dispPosY = 0;

    AdjustPosition(CurrTiming->acv);

    HorVer.fbSizeX = 640;
    HorVer.fbSizeY = CurrTiming->acv * 2;
    HorVer.panPosX = 0;
    HorVer.panPosY = 0;
    HorVer.panSizeX = 640;
    HorVer.panSizeY = CurrTiming->acv * 2;
    HorVer.xfbMode = VI_XFBMODE_SF;
    HorVer.wordPerLine = 40;
    HorVer.stride = 40;
    HorVer.readWidth = 40;
    HorVer.offsetX = 0;
    HorVer.black = TRUE;
    HorVer.threeD = FALSE;

    OSInitThreadQueue(&retraceQueue);

    reg = VI_HW_REGS[VI_DI0_H];
    reg &= ~VI_DI_INT;
    VI_HW_REGS[VI_DI0_H] = reg;

    reg = VI_HW_REGS[VI_DI1_H];
    reg &= ~VI_DI_INT;
    VI_HW_REGS[VI_DI1_H] = reg;

    PreCB = NULL;
    PostCB = NULL;

    __OSSetInterruptHandler(OS_INTR_PI_VI, __VIRetraceHandler);
    __OSUnmaskInterrupts(OS_INTR_MASK(OS_INTR_PI_VI));

    OSRegisterShutdownFunction(&ShutdownFunctionInfo);

    switch (VIGetTvFormat()) {
    case VI_TVFORMAT_PAL: {
        THD_TIME_TO_DIMMING = VI_MINUTES_50HZ(5);
        NEW_TIME_TO_DIMMING = VI_MINUTES_50HZ(5);
        THD_TIME_TO_DVD_STOP = VI_MINUTES_50HZ(30);
        break;
    }

    default: {
        THD_TIME_TO_DIMMING = VI_MINUTES_60HZ(5);
        NEW_TIME_TO_DIMMING = VI_MINUTES_60HZ(5);
        THD_TIME_TO_DVD_STOP = VI_MINUTES_60HZ(30);
        break;
    }
    }

    _gIdleCount_dimming = 0;
    _gIdleCount_dvd = 0;
    g_current_time_to_dim = 0;
    __VIDimming_All_Clear = TRUE;
    __VIDimmingState = 0;

    VIEnableDimming(TRUE);
    EnableDVDStop(FALSE);

    __VISetRevolutionModeSimple();
}

void VIWaitForRetrace(void) {
    BOOL enabled;
    u32 startCount;

    enabled = OSDisableInterrupts();
    startCount = retraceCount;
    do {
        OSSleepThread(&retraceQueue);
    } while (startCount == retraceCount);

    OSRestoreInterrupts(enabled);
}

static inline void CalcFieldAddrs(u32 bufAddr, u16 panPosX, u16 panPosY,
                                  u8 wordPerLine, u32 xfbMode, u16 dispPosY,
                                  u32* top, u32* bottom) {
    u32 bytesPerLine;
    u32 temp;

    bytesPerLine = wordPerLine << 5;
    *top = bufAddr + ((panPosX & 0xFFFFFFF0) << 1) + bytesPerLine * panPosY;
    *bottom = xfbMode == VI_XFBMODE_SF ? *top : *top + bytesPerLine;

    if (dispPosY % 2 == 1) {
        temp = *top;
        *top = *bottom;
        *bottom = temp;
    }

    *top &= 0x3FFFFFFF;
    *bottom &= 0x3FFFFFFF;
}

static void setFbbRegs(VIPosition* pos, u32* top, u32* bottom, u32* rightTop,
                       u32* rightBottom) {
    u32 shifted;

    CalcFieldAddrs(pos->bufAddr, pos->panPosX, pos->adjPanPosY,
                   pos->wordPerLine, pos->xfbMode, pos->adjDispPosY, top,
                   bottom);

    if (pos->threeD) {
        CalcFieldAddrs(pos->rightBufAddr, pos->panPosX, pos->adjPanPosY,
                       pos->wordPerLine, pos->xfbMode, pos->adjDispPosY,
                       rightTop, rightBottom);
    }

    if (*top < 0x01000000 && *bottom < 0x01000000 && *rightTop < 0x01000000 &&
        *rightBottom < 0x01000000) {
        shifted = 0;
    } else {
        shifted = 1;
    }

    if (shifted) {
        *top >>= 5;
        *bottom >>= 5;
        *rightTop >>= 5;
        *rightBottom >>= 5;
    }

    regs[VI_TFBL_L] = *top & 0xFFFF;
    changed |= VI_REG_BIT(VI_TFBL_L);

    regs[VI_TFBL_H] = *top >> 16 | pos->offsetX << 8 | shifted << 12;
    changed |= VI_REG_BIT(VI_TFBL_H);

    regs[VI_BFBL_L] = *bottom & 0xFFFF;
    changed |= VI_REG_BIT(VI_BFBL_L);

    regs[VI_BFBL_H] = *bottom >> 16;
    changed |= VI_REG_BIT(VI_BFBL_H);

    if (pos->threeD) {
        regs[VI_TFBR_L] = *rightTop & 0xFFFF;
        changed |= VI_REG_BIT(VI_TFBR_L);

        regs[VI_TFBR_H] = *rightTop >> 16;
        changed |= VI_REG_BIT(VI_TFBR_H);

        regs[VI_BFBR_L] = *rightBottom & 0xFFFF;
        changed |= VI_REG_BIT(VI_BFBR_L);

        regs[VI_BFBR_H] = *rightBottom >> 16;
        changed |= VI_REG_BIT(VI_BFBR_H);
    }
}

static void setVerticalRegs(u16 dispPosY, u16 dispSizeY, u8 equ, u16 acv,
                            u16 prbOdd, u16 prbEven, u16 psbOdd, u16 psbEven,
                            BOOL black) {
    u16 regPrbOdd;
    u16 regPrbEven;
    u16 regPsbOdd;
    u16 regPsbEven;
    u16 regAcv;
    s32 c;
    s32 d;

    if (regs[VI_VICLK] & VI_VICLK_SPEED) {
        c = 1;
        d = 2;
    } else {
        c = 2;
        d = 1;
    }

    if (dispPosY % 2 == 0) {
        regPrbOdd = prbOdd + d * dispPosY;
        regPrbEven = prbEven + d * dispPosY;
        regPsbOdd = psbOdd + d * (c * acv - dispSizeY - dispPosY);
        regPsbEven = psbEven + d * (c * acv - dispSizeY - dispPosY);
    } else {
        regPrbOdd = prbEven + d * dispPosY;
        regPrbEven = prbOdd + d * dispPosY;
        regPsbOdd = psbEven + d * (c * acv - dispSizeY - dispPosY);
        regPsbEven = psbOdd + d * (c * acv - dispSizeY - dispPosY);
    }

    regAcv = dispSizeY / c;

    if (black) {
        regPrbOdd += 2 * regAcv - 2;
        regPsbOdd += 2;
        regPrbEven += 2 * regAcv - 2;
        regPsbEven += 2;
        regAcv = 0;
    }

    regs[VI_VTR] = equ | regAcv << 4;
    changed |= VI_REG_BIT(VI_VTR);

    regs[VI_VTO_L] = regPrbOdd;
    changed |= VI_REG_BIT(VI_VTO_L);

    regs[VI_VTO_H] = regPsbOdd;
    changed |= VI_REG_BIT(VI_VTO_H);

    regs[VI_VTE_L] = regPrbEven;
    changed |= VI_REG_BIT(VI_VTE_L);

    regs[VI_VTE_H] = regPsbEven;
    changed |= VI_REG_BIT(VI_VTE_H);
}

static inline void SetInterruptRegs(VITiming* tm) {
    u16 h;
    u16 v;
    u16 odd;

    v = tm->numLines / 2;
    odd = tm->numLines % 2;
    h = odd ? tm->hlw : 0;
    v++;
    h++;

    regs[VI_DI0_L] = h;
    changed |= VI_REG_BIT(VI_DI0_L);

    regs[VI_DI0_H] = v | VI_DI_ENB;
    changed |= VI_REG_BIT(VI_DI0_H);
}

static inline void SetDisplayConfig(void) {
    u32 oldClock;
    u32 clock;
    u32 oldDcr;
    u32 dcr;
    u32 scanMode;

    oldDcr = regs[VI_DCR];
    oldClock = regs[VI_VICLK];
    scanMode = HorVer.scanMode;

    if (scanMode == VI_SCANMODE_PROG || scanMode == VI_SCANMODE_3D) {
        dcr = oldDcr & ~VI_DCR_NIN | VI_DCR_NIN;
        clock = oldClock & ~VI_VICLK_SPEED | VI_VICLK_54MHZ;
    } else {
        dcr = oldDcr & ~VI_DCR_NIN | (scanMode & 1) << 2;
        clock = oldClock & ~VI_VICLK_SPEED;
    }

    dcr = (dcr & ~VI_DCR_DLR | HorVer.threeD << 3) & ~VI_DCR_FMT;

    if (HorVer.tvFormat == VI_TVFORMAT_PAL ||
        HorVer.tvFormat == VI_TVFORMAT_MPAL ||
        HorVer.tvFormat == VI_TVFORMAT_DEBUG) {
        dcr |= HorVer.tvFormat << 8;
    }

    regs[VI_DCR] = dcr;
    regs[VI_VICLK] = clock;
    changed |= VI_REG_BIT(VI_DCR);
    changed |= VI_REG_BIT(VI_VICLK);
}

static inline void SetScalingRegs(u16 panSizeX, u16 dispSizeX, BOOL threeD) {
    u32 scale;

    panSizeX = threeD ? panSizeX * 2 : panSizeX;

    if (panSizeX < dispSizeX) {
        scale = (dispSizeX + (u32)(panSizeX << 8) - 1) / dispSizeX;

        regs[VI_HSR] = scale | 1 << 12;
        changed |= VI_REG_BIT(VI_HSR);

        regs[VI_0x70] = panSizeX;
        changed |= VI_REG_BIT(VI_0x70);
    } else {
        regs[VI_HSR] = 1 << 8;
        changed |= VI_REG_BIT(VI_HSR);
    }
}

static inline void SetHorizontalRegs(VITiming* tm, u16 dispPosX,
                                     u16 dispSizeX) {
    u32 hbe;
    u32 hbs;

    regs[VI_HTR0_L] = tm->hlw;
    changed |= VI_REG_BIT(VI_HTR0_L);

    regs[VI_HTR0_H] = tm->hce | tm->hcs << 8;
    changed |= VI_REG_BIT(VI_HTR0_H);

    hbe = tm->hbe - 40 + dispPosX;
    hbs = tm->hbs + 40 + dispPosX - (VI_MAX_WIDTH - dispSizeX);

    regs[VI_HTR1_L] = tm->hsy | (hbe & 0x1FF) << 7;
    changed |= VI_REG_BIT(VI_HTR1_L);

    regs[VI_HTR1_H] = hbe >> 9 | hbs << 1;
    changed |= VI_REG_BIT(VI_HTR1_H);
}

static inline void SetBurstRegs(VITiming* tm) {
    regs[VI_BBEI_L] = tm->bs1 | tm->be1 << 5;
    changed |= VI_REG_BIT(VI_BBEI_L);

    regs[VI_BBEI_H] = tm->bs3 | tm->be3 << 5;
    changed |= VI_REG_BIT(VI_BBEI_H);

    regs[VI_BBOI_L] = tm->bs2 | tm->be2 << 5;
    changed |= VI_REG_BIT(VI_BBOI_L);

    regs[VI_BBOI_H] = tm->bs4 | tm->be4 << 5;
    changed |= VI_REG_BIT(VI_BBOI_H);
}

static inline void SetPictureConfig(u16 fbSizeX, u32 xfbMode, u16 panPosX,
                                    u16 panSizeX, u8* wordPerLine, u8* stride,
                                    u8* readWidth, u8* offsetX) {
    *wordPerLine = (fbSizeX + 15) / 16;
    *stride = xfbMode == VI_XFBMODE_SF ? *wordPerLine : (u8)(*wordPerLine * 2);
    *offsetX = panPosX % 16;
    *readWidth = (*offsetX + panSizeX + 15) / 16;

    regs[VI_HSW] = *stride | *readWidth << 8;
    changed |= VI_REG_BIT(VI_HSW);
}

void VIConfigure(const GXRenderModeObj* rmo) {
    static u32 message = 0;

    VITiming* tm;
    u32 scanMode;
    u32 bootFormat;
    u32 gameFormat;
    BOOL enabled = OSDisableInterrupts();

    scanMode = VI_TVMODE_SCANMODE(rmo->tvInfo);
    if (HorVer.scanMode != scanMode) {
        changeMode = 1;
        HorVer.scanMode = scanMode;
    }

    gameFormat = VI_TVMODE_FORMAT(rmo->tvInfo);
    bootFormat = OS_TV_FORMAT;

    if (gameFormat == VI_TVFORMAT_DEBUG_PAL) {
        if (message == 0) {
            message = 1;
            OSReport("***************************************\n");
            OSReport(" ! ! ! C A U T I O N ! ! !             \n");
            OSReport("This TV format \"DEBUG_PAL\" is only for \n");
            OSReport("temporary solution until PAL DAC board \n");
            OSReport("is available. Please do NOT use this   \n");
            OSReport("mode in real games!!!                  \n");
            OSReport("***************************************\n");
        }
    }

    switch (bootFormat) {
    case VI_TVFORMAT_NTSC:
    case VI_TVFORMAT_MPAL:
    case VI_TVFORMAT_6:
    case VI_TVFORMAT_7: {
        if (gameFormat == VI_TVFORMAT_NTSC || gameFormat == VI_TVFORMAT_MPAL ||
            gameFormat == VI_TVFORMAT_6 || gameFormat == VI_TVFORMAT_7) {
            break;
        }

        goto panic;
    }

    case VI_TVFORMAT_PAL:
    case VI_TVFORMAT_EURGB60: {
        if (gameFormat == VI_TVFORMAT_PAL ||
            gameFormat == VI_TVFORMAT_EURGB60) {
            break;
        }
    }

    default: {
    panic:
#line 2542
        OS_ERROR("VIConfigure(): Tried to change mode from (%d) to (%d), "
                 "which is forbidden\n",
                 bootFormat, gameFormat);
        break;
    }
    }

    if (gameFormat == VI_TVFORMAT_NTSC || gameFormat == VI_TVFORMAT_MPAL) {
        HorVer.tvFormat = bootFormat;
    } else {
        HorVer.tvFormat = gameFormat;
    }

    HorVer.dispPosX = rmo->viXOrigin;
    HorVer.dispPosY = HorVer.scanMode == VI_SCANMODE_DS
                          ? (u16)(rmo->viYOrigin * 2)
                          : rmo->viYOrigin;
    HorVer.dispSizeX = rmo->viWidth;
    HorVer.fbSizeX = rmo->fbWidth;
    HorVer.fbSizeY = rmo->xfbHeight;
    HorVer.xfbMode = rmo->xfbMode;
    HorVer.panSizeX = HorVer.fbSizeX;
    HorVer.panSizeY = HorVer.fbSizeY;
    HorVer.panPosX = 0;
    HorVer.panPosY = 0;

    HorVer.dispSizeY =
        HorVer.scanMode == VI_SCANMODE_PROG  ? HorVer.panSizeY
        : HorVer.scanMode == VI_SCANMODE_3D  ? HorVer.panSizeY
        : HorVer.xfbMode == VI_XFBMODE_SF    ? (u16)(HorVer.panSizeY * 2)
                                             : HorVer.panSizeY;

    HorVer.threeD = HorVer.scanMode == VI_SCANMODE_3D ? TRUE : FALSE;

    tm = getTiming(VI_TVMODE(HorVer.tvFormat, HorVer.scanMode));
    HorVer.timing = tm;

    AdjustPosition(tm->acv);
    SetInterruptRegs(tm);
    SetDisplayConfig();
    SetScalingRegs(HorVer.panSizeX, HorVer.dispSizeX, HorVer.threeD);
    SetHorizontalRegs(tm, HorVer.adjDispPosX, HorVer.dispSizeX);
    SetBurstRegs(tm);
    SetPictureConfig(HorVer.fbSizeX, HorVer.xfbMode, HorVer.panPosX,
                     HorVer.panSizeX, &HorVer.wordPerLine, &HorVer.stride,
                     &HorVer.readWidth, &HorVer.offsetX);

    if (FBSet) {
        setFbbRegs(&HorVer, &HorVer.topAddr, &HorVer.bottomAddr,
                   &HorVer.rightTopAddr, &HorVer.rightBottomAddr);
    }

    setVerticalRegs(HorVer.adjDispPosY, HorVer.adjDispSizeY, tm->equ, tm->acv,
                    tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);

    OSRestoreInterrupts(enabled);
}

void VIConfigurePan(u16 x, u16 y, u16 w, u16 h) {
    BOOL enabled;
    VITiming* tm;

    enabled = OSDisableInterrupts();
    HorVer.panPosX = x;
    HorVer.panPosY = y;
    HorVer.panSizeX = w;
    HorVer.panSizeY = h;

    HorVer.dispSizeY =
        HorVer.scanMode == VI_SCANMODE_PROG  ? HorVer.panSizeY
        : HorVer.scanMode == VI_SCANMODE_3D  ? HorVer.panSizeY
        : HorVer.xfbMode == VI_XFBMODE_SF    ? (u16)(HorVer.panSizeY * 2)
                                             : HorVer.panSizeY;

    tm = HorVer.timing;

    AdjustPosition(tm->acv);
    SetScalingRegs(HorVer.panSizeX, HorVer.dispSizeX, HorVer.threeD);
    SetPictureConfig(HorVer.fbSizeX, HorVer.xfbMode, HorVer.panPosX,
                     HorVer.panSizeX, &HorVer.wordPerLine, &HorVer.stride,
                     &HorVer.readWidth, &HorVer.offsetX);

    if (FBSet) {
        setFbbRegs(&HorVer, &HorVer.topAddr, &HorVer.bottomAddr,
                   &HorVer.rightTopAddr, &HorVer.rightBottomAddr);
    }

    setVerticalRegs(HorVer.adjDispPosY, HorVer.dispSizeY, tm->equ, tm->acv,
                    tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);

    OSRestoreInterrupts(enabled);
}

void VIFlush(void) {
    u32 index;
    BOOL enabled = OSDisableInterrupts();

    shdwChangeMode |= changeMode;
    changeMode = 0;
    shdwChanged |= changed;

    while (changed != 0) {
        index = CountLeadingZeros64(changed);
        shdwRegs[index] = regs[index];
        changed &= ~VI_REG_BIT(index);
    }

    flushFlag = TRUE;
    flushFlag3in1 = TRUE;
    NextBufAddr = HorVer.bufAddr;

    OSRestoreInterrupts(enabled);
}

void VISetNextFrameBuffer(void* fb) {
    BOOL enabled = OSDisableInterrupts();

    HorVer.bufAddr = (u32)fb;
    FBSet = 1;
    setFbbRegs(&HorVer, &HorVer.topAddr, &HorVer.bottomAddr,
               &HorVer.rightTopAddr, &HorVer.rightBottomAddr);

    OSRestoreInterrupts(enabled);
}

void* VIGetCurrentFrameBuffer(void) {
    return (void*)CurrBufAddr;
}

void VISetBlack(BOOL black) {
    VITiming* tm;
    BOOL enabled = OSDisableInterrupts();

    HorVer.black = black;
    tm = HorVer.timing;
    setVerticalRegs(HorVer.adjDispPosY, HorVer.dispSizeY, tm->equ, tm->acv,
                    tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);

    OSRestoreInterrupts(enabled);
}

s32 VIGetRetraceCount(void) {
    return retraceCount;
}

u32 VIGetCurrentLine(void) {
    u32 line;
    VITiming* tm = CurrTiming;
    BOOL enabled = OSDisableInterrupts();

    line = GetCurrentHalfLine();
    OSRestoreInterrupts(enabled);

    if (line >= tm->numLines) {
        line -= tm->numLines;
    }

    return line >> 1;
}

VITVFormat VIGetTvFormat(void) {
    u32 format;
    BOOL enabled = OSDisableInterrupts();

    switch (CurrTvMode) {
    case VI_TVFORMAT_NTSC:
    case VI_TVFORMAT_DEBUG:
    case VI_TVFORMAT_6:
    case VI_TVFORMAT_7: {
        format = VI_TVFORMAT_NTSC;
        break;
    }

    case VI_TVFORMAT_PAL:
    case VI_TVFORMAT_DEBUG_PAL: {
        format = VI_TVFORMAT_PAL;
        break;
    }

    case VI_TVFORMAT_MPAL:
    case VI_TVFORMAT_EURGB60: {
        format = CurrTvMode;
        break;
    }
    }

    OSRestoreInterrupts(enabled);
    return format;
}

VIScanMode VIGetScanMode(void) {
    u32 mode;
    BOOL enabled = OSDisableInterrupts();
    u32 clock = VI_HW_REGS[VI_VICLK] & VI_VICLK_SPEED;

    if (clock == VI_VICLK_54MHZ) {
        mode = VI_SCANMODE_PROG;
    } else {
        mode = (VI_HW_REGS[VI_DCR] & VI_DCR_NIN) >> 2 == 0 ? VI_SCANMODE_INT
                                                         : VI_SCANMODE_DS;
    }

    OSRestoreInterrupts(enabled);
    return mode;
}

u32 VIGetDTVStatus(void) {
    u32 status;
    BOOL enabled = OSDisableInterrupts();

    status = VI_HW_REGS[VI_VISEL] & 3;
    OSRestoreInterrupts(enabled);

    return status & VI_VISEL_COMPONENT;
}

void __VIDisplayPositionToXY(u32 h, u32 v, s16* x, s16* y) {
    u32 line = ((v - 1) << 1) + (h - 1) / CurrTiming->hlw;

    if (HorVer.scanMode == VI_SCANMODE_INT) {
        if (line < CurrTiming->numLines) {
            if (line < CurrTiming->equ * 3 + CurrTiming->prbOdd) {
                *y = -1;
            } else if (line >= CurrTiming->numLines - CurrTiming->psbOdd) {
                *y = -1;
            } else {
                *y = (line - CurrTiming->equ * 3 - CurrTiming->prbOdd) & ~1;
            }
        } else {
            line -= CurrTiming->numLines;

            if (line < CurrTiming->equ * 3 + CurrTiming->prbEven) {
                *y = -1;
            } else if (line >= CurrTiming->numLines - CurrTiming->psbEven) {
                *y = -1;
            } else {
                *y = ((line - CurrTiming->equ * 3 - CurrTiming->prbEven) & ~1) +
                     1;
            }
        }
    } else if (HorVer.scanMode == VI_SCANMODE_DS) {
        if (line >= CurrTiming->numLines) {
            line -= CurrTiming->numLines;
        }

        if (line < CurrTiming->equ * 3 + CurrTiming->prbOdd) {
            *y = -1;
        } else if (line >= CurrTiming->numLines - CurrTiming->psbOdd) {
            *y = -1;
        } else {
            *y = (line - CurrTiming->equ * 3 - CurrTiming->prbOdd) & ~1;
        }
    } else if (HorVer.scanMode == VI_SCANMODE_PROG) {
        if (line < CurrTiming->numLines) {
            if (line < CurrTiming->equ * 3 + CurrTiming->prbOdd) {
                *y = -1;
            } else if (line >= CurrTiming->numLines - CurrTiming->psbOdd) {
                *y = -1;
            } else {
                *y = line - CurrTiming->equ * 3 - CurrTiming->prbOdd;
            }
        } else {
            line -= CurrTiming->numLines;

            if (line < CurrTiming->equ * 3 + CurrTiming->prbEven) {
                *y = -1;
            } else if (line >= CurrTiming->numLines - CurrTiming->psbEven) {
                *y = -1;
            } else {
                *y = (line - CurrTiming->equ * 3 - CurrTiming->prbEven) & ~1;
            }
        }
    }

    *x = h - 1;
}

BOOL VIEnableDimming(BOOL enable) {
    BOOL old = __VIDimmingFlag_Enable;

    if (enable == TRUE && !SCGetScreenSaverMode()) {
        enable = FALSE;
    }

    __VIDimmingFlag_Enable = enable;
    return old;
}

u32 VISetTimeToDimming(u32 time) {
    u32 old = g_current_time_to_dim;
    g_current_time_to_dim = time;

    SetNewDimmingTime(VIGetTvFormat());
    return old;
}

BOOL __VIResetRFIdle(void) {
    __VIDimmingFlag_RF_IDLE = FALSE;
    return TRUE;
}
