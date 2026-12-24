#include <revolution/OS.h>
#include <revolution/WPAD.h>

#include <string.h>

/*
 * The names of the report handlers, the get*() functions and the global
 * variables are from the symbol map. The names of the other helpers, the
 * parameters and the locals are guesses.
 */

extern const f32 PI;

#define DPD_MAX_X 1023
#define DPD_MAX_Y 767

#define REPORT_BUTTON_MASK 0x9F1F

#define EXT_INIT_RETRY_MAX 32

typedef void (*WPADReportHandler)(u8 port, u8* pReport);

u8 _devType[WPAD_MAX_CONTROLLERS];
u8 _devMode[WPAD_MAX_CONTROLLERS];
u8 _retryCnt[WPAD_MAX_CONTROLLERS];
u8 _recv_3f[WPAD_MAX_CONTROLLERS];
u8 _recv_3e[WPAD_MAX_CONTROLLERS];

u8 checkBuffer[RPT_MAX_SIZE];

void abortInitExtension(s32 chan, s32 result);
void __a1_20_status_report(u8 port, u8* pReport);
void __a1_21_user_data(u8 port, u8* pReport);
void __a1_22_ack(u8 port, u8* pReport);
void __a1_30_data_type(u8 port, u8* pReport);
void __a1_31_data_type(u8 port, u8* pReport);
void __a1_32_data_type(u8 port, u8* pReport);
void __a1_33_data_type(u8 port, u8* pReport);
void __a1_34_data_type(u8 port, u8* pReport);
void __a1_35_data_type(u8 port, u8* pReport);
void __a1_36_data_type(u8 port, u8* pReport);
void __a1_37_data_type(u8 port, u8* pReport);
void __a1_3d_data_type(u8 port, u8* pReport);
void __a1_3e_data_type(u8 port, u8* pReport);
void __a1_3f_data_type(u8 port, u8* pReport);
void __a1_unused_report(u8 port, u8* pReport);

WPADReportHandler __a1_input_reports_array[] = {
    __a1_20_status_report, // 0x20
    __a1_21_user_data,     // 0x21
    __a1_22_ack,           // 0x22
    __a1_unused_report,    // 0x23
    __a1_unused_report,    // 0x24
    __a1_unused_report,    // 0x25
    __a1_unused_report,    // 0x26
    __a1_unused_report,    // 0x27
    __a1_unused_report,    // 0x28
    __a1_unused_report,    // 0x29
    __a1_unused_report,    // 0x2A
    __a1_unused_report,    // 0x2B
    __a1_unused_report,    // 0x2C
    __a1_unused_report,    // 0x2D
    __a1_unused_report,    // 0x2E
    __a1_unused_report,    // 0x2F
    __a1_30_data_type,     // 0x30
    __a1_31_data_type,     // 0x31
    __a1_32_data_type,     // 0x32
    __a1_33_data_type,     // 0x33
    __a1_34_data_type,     // 0x34
    __a1_35_data_type,     // 0x35
    __a1_36_data_type,     // 0x36
    __a1_37_data_type,     // 0x37
    __a1_unused_report,    // 0x38
    __a1_unused_report,    // 0x39
    __a1_unused_report,    // 0x3A
    __a1_unused_report,    // 0x3B
    __a1_unused_report,    // 0x3C
    __a1_3d_data_type,     // 0x3D
    __a1_3e_data_type,     // 0x3E
    __a1_3f_data_type,     // 0x3F
};

u8 checkInvalidData[RPT_MAX_SIZE] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

static void __readExtType(s32 chan) {
    WPADCB* p = _wpdcb[chan];

    WPADiClearQueue(&p->extCmdQueue);
    WPADiSendSetReportType(&p->extCmdQueue, p->dataFormat, abortInitExtension);
    WPADiSendWriteDataCmd(&p->extCmdQueue, 0x55, WM_REG_EXTENSION_F0,
                          abortInitExtension);
    WPADiSendWriteDataCmd(&p->extCmdQueue, 0, WM_REG_EXTENSION_FB,
                          abortInitExtension);
    WPADiSendReadData(&p->extCmdQueue, p->wmReadDataBuf, 2,
                      WM_REG_EXTENSION_DEV_MODE, abortInitExtension);
}

static void __initExtension(s32 chan) {
    _retryCnt[chan] = 0;
    __readExtType(chan);
}

void abortInitExtension(s32 chan, s32 result) {
    WPADCB* p = _wpdcb[chan];
    u8 devType;

    if (result == WPAD_ERR_OK) {
        return;
    }

    WPADiClearQueue(&p->extCmdQueue);

    if (result == WPAD_ERR_NO_CONTROLLER) {
        devType = WPAD_DEV_NOT_FOUND;
    } else if (p->wpInfo.attach) {
        if (_retryCnt[chan]++ < EXT_INIT_RETRY_MAX) {
            __readExtType(chan);
            return;
        }

        devType = WPAD_DEV_NOT_SUPPORTED;
    } else {
        WPADiSendSetReportType(&p->extCmdQueue, p->dataFormat, NULL);
        return;
    }

    p->devType = devType;
    if (p->extensionCB != NULL) {
        p->extensionCB(chan, devType);
    }
}

// The two masked joins are guesses. Some masks have no effect on the value (0xFFFF
// here, 0x00FF and 0xFF00 for two bytes), but the compiler drops them only after
// it has ordered the instructions, and the handlers match only with them.
static s16 __joinMaskedS16(s16 a, u16 maskA, s16 b, u16 maskB) {
    return (s16)(a & maskA) | (b & maskB);
}

static s16 __joinDpdBits(int low, int high) {
    return __joinMaskedS16(low, 0xFFFF, high, 0x0300);
}

// NOTE: Not matching yet. The original loads the trace id 2 before 3, ours loads
// 3 first, and four registers follow from that. The cause is in the code before
// the check of result: the rest of the function does not change it. With one more
// constant there (motor = 7) the order is right. Tried: other loops and types,
// helpers for the defaults, masks, and dead stores.
// The Forecast Channel decompilation (doldecomp/forecast) matches a later
// version of this function, which takes two parameters and sorts the objects.
// Its forms that fit here change nothing: a second counter (u8 k) for any of the
// three loops, its order of the locals, separate sum, offset and j per loop,
// local copies of the parameters, const or sized default arrays, the object
// through a pointer, and chained stores of the defaults (about 970 forms, at
// best the same 18 lines).
void getDevConfig(s32 chan, s32 result, WPADStatus* pStatus, u8* pReport) {
    s16 defaultX[] = {127, 127, 896, 896};
    s16 defaultY[] = {93, 674, 674, 93};

    WPADCB* p = _wpdcb[chan];
    u8* pBuffer = p->wmReadDataPtr;
    u8 i;
    int offset;
    int sum;
    int j;

    for (i = 0; i < WPAD_MAX_DPD_OBJECTS; i++) {
        pStatus->obj[i].x = defaultX[i];
        pStatus->obj[i].y = defaultY[i];
        pStatus->obj[i].size = p->defaultDpdSize;
        pStatus->obj[i].traceId = i;
    }

    p->devConfig.accX0g = 530;
    p->devConfig.accY0g = 530;
    p->devConfig.accZ0g = 530;
    p->devConfig.accX1g = 636;
    p->devConfig.accY1g = 636;
    p->devConfig.accZ1g = 636;
    p->devConfig.volume = 0;
    p->devConfig.motor = 0;

    if (result != WPAD_ERR_OK) {
        return;
    }

    if (p->configIndex == 0) {
        for (i = 0; i < WPAD_MAX_CONFIG_BLOCKS; i++) {
            offset = i * WPAD_DPD_CONFIG_BLOCK_SIZE;
            sum = 0;

            for (j = offset; j < offset + WPAD_DPD_CONFIG_BLOCK_CHECKSUM; j++) {
                sum += pBuffer[j];
            }

            if ((u8)(sum + WPAD_CONFIG_BLOCK_CHECKSUM_BIAS) ==
                pBuffer[offset + WPAD_DPD_CONFIG_BLOCK_CHECKSUM]) {
                DEBUGPrint("Dpd Setting is ok.\n");

                pStatus->obj[0].x = __joinDpdBits(pReport[offset + 0],
                                                  (pReport[offset + 2] &
                                                   0x30) << 4);
                pStatus->obj[0].y =
                    DPD_MAX_Y -
                        __joinDpdBits(pReport[offset + 1],
                                      (pReport[offset + 2] & 0xC0) << 2);
                pStatus->obj[0].size = p->defaultDpdSize;
                pStatus->obj[0].traceId = 0;

                pStatus->obj[1].x = __joinDpdBits(pReport[offset + 3],
                                                  (pReport[offset + 2] &
                                                   0x03) << 8);
                pStatus->obj[1].y =
                    DPD_MAX_Y -
                        __joinDpdBits(pReport[offset + 4],
                                      (pReport[offset + 2] & 0x0C) << 6);
                pStatus->obj[1].size = p->defaultDpdSize;
                pStatus->obj[1].traceId = 1;

                pStatus->obj[2].x = __joinDpdBits(pReport[offset + 5],
                                                  (pReport[offset + 7] &
                                                   0x30) << 4);
                pStatus->obj[2].y =
                    DPD_MAX_Y -
                        __joinDpdBits(pReport[offset + 6],
                                      (pReport[offset + 7] & 0xC0) << 2);
                pStatus->obj[2].size = p->defaultDpdSize;
                pStatus->obj[2].traceId = 2;

                pStatus->obj[3].x = __joinDpdBits(pReport[offset + 8],
                                                  (pReport[offset + 7] &
                                                   0x03) << 8);
                pStatus->obj[3].y =
                    DPD_MAX_Y -
                        __joinDpdBits(pReport[offset + 9],
                                      (pReport[offset + 7] & 0x0C) << 6);
                pStatus->obj[3].size = p->defaultDpdSize;
                pStatus->obj[3].traceId = 3;
                break;
            }

            DEBUGPrint("Dpd Setting is broken.\n");
        }
    } else {
        DEBUGPrint("Old Firmware uses default values because it has no Dpd "
                   "Setting.\n");
    }

    for (i = 0; i < WPAD_MAX_CONFIG_BLOCKS; i++) {
        offset = i * WPAD_DEV_CONFIG_BLOCK_SIZE;
        sum = 0;
        if (p->configIndex == 0) {
            offset += WPAD_MAX_CONFIG_BLOCKS * WPAD_DPD_CONFIG_BLOCK_SIZE;
        }

        for (j = offset; j < offset + WPAD_DEV_CONFIG_BLOCK_CHECKSUM; j++) {
            sum += pBuffer[j];
        }

        if ((u8)(sum + WPAD_CONFIG_BLOCK_CHECKSUM_BIAS) ==
            pBuffer[offset + WPAD_DEV_CONFIG_BLOCK_CHECKSUM]) {
            DEBUGPrint("Acc is ok.\n");

            p->devConfig.accX0g =
                pBuffer[offset + 0] << 2 | (pBuffer[offset + 3] >> 4 & 3);
            p->devConfig.accY0g =
                pBuffer[offset + 1] << 2 | (pBuffer[offset + 3] >> 2 & 3);
            p->devConfig.accZ0g =
                pBuffer[offset + 2] << 2 | (pBuffer[offset + 3] & 3);
            p->devConfig.accX1g =
                pBuffer[offset + 4] << 2 | (pBuffer[offset + 7] >> 4 & 3);
            p->devConfig.accY1g =
                pBuffer[offset + 5] << 2 | (pBuffer[offset + 7] >> 2 & 3);
            p->devConfig.accZ1g =
                pBuffer[offset + 6] << 2 | (pBuffer[offset + 7] & 3);
            p->devConfig.volume = pBuffer[offset + 8] & 0x7F;
            p->devConfig.motor = pBuffer[offset + 8] & 0x80;
            break;
        }

        DEBUGPrint("Acc is broken.\n");
    }

    DEBUGPrint("0G:  accX = %d,  accY = %d,  accZ = %d\n", p->devConfig.accX0g,
               p->devConfig.accY0g, p->devConfig.accZ0g);
    DEBUGPrint("1G:  accX = %d,  accY = %d,  accZ = %d\n", p->devConfig.accX1g,
               p->devConfig.accY1g, p->devConfig.accZ1g);
    DEBUGPrint("Volume: %d,   Motor: %d\n", p->devConfig.volume,
               p->devConfig.motor);
}

const f32 PI = 3.141592f;

void getExtConfig(s32 chan, s32 result) {
    WPADCB* p = _wpdcb[chan];
    u8* pBuffer = p->wmReadDataPtr;
    int valid = -1;
    int i, j;
    int offset;
    int sum;

    switch (result) {
    case WPAD_ERR_NO_CONTROLLER: {
        p->devType = WPAD_DEV_NOT_FOUND;
        break;
    }

    case WPAD_ERR_OK: {
        p->devType = _devType[chan];
        break;
    }

    default: {
        p->devType = WPAD_DEV_NOT_SUPPORTED;
        break;
    }
    }

    p->devMode = _devMode[chan];

    if (p->devType == WPAD_DEV_FREESTYLE || p->devType == WPAD_DEV_CLASSIC) {
        WPADiDecode(chan, pBuffer, WM_EXTENSION_CONFIG_SIZE,
                    (u16)WM_REG_EXTENSION_CONFIG);

        for (i = 0; i < WPAD_MAX_CONFIG_BLOCKS; i++) {
            offset = i * 16;
            sum = 0;

            for (j = offset; j < offset + 14; j++) {
                sum += pBuffer[j];
            }

            if ((u8)(sum + 0x55) == pBuffer[offset + 14] &&
                (u8)(sum + 0xAA) == pBuffer[offset + 15]) {
                valid = offset;
            }
        }

        switch (p->devType) {
        case WPAD_DEV_FREESTYLE: {
            if (valid < 0) {
                DEBUGPrint("check sum error.\n");

                p->extConfig.u.fs.accX0g = 512;
                p->extConfig.u.fs.accY0g = 512;
                p->extConfig.u.fs.accZ0g = 512;
                p->extConfig.u.fs.accX1g = 716;
                p->extConfig.u.fs.accY1g = 716;
                p->extConfig.u.fs.accZ1g = 716;
            } else {
                p->extConfig.u.fs.accX0g =
                    pBuffer[valid + 0] << 2 | (pBuffer[valid + 3] >> 4 & 3);
                p->extConfig.u.fs.accY0g =
                    pBuffer[valid + 1] << 2 | (pBuffer[valid + 3] >> 2 & 3);
                p->extConfig.u.fs.accZ0g =
                    pBuffer[valid + 2] << 2 | (pBuffer[valid + 3] & 3);
                p->extConfig.u.fs.accX1g =
                    pBuffer[valid + 4] << 2 | (pBuffer[valid + 7] >> 4 & 3);
                p->extConfig.u.fs.accY1g =
                    pBuffer[valid + 5] << 2 | (pBuffer[valid + 7] >> 2 & 3);
                p->extConfig.u.fs.accZ1g =
                    pBuffer[valid + 6] << 2 | (pBuffer[valid + 7] & 3);

                p->extConfig.u.fs.at_0x04 = (s8)pBuffer[valid + 8];
                p->extConfig.u.fs.at_0x02 = (s8)pBuffer[valid + 9];
                p->extConfig.u.fs.stickXCenter = (s8)pBuffer[valid + 10];
                p->extConfig.u.fs.at_0x0a = (s8)pBuffer[valid + 11];
                p->extConfig.u.fs.at_0x08 = (s8)pBuffer[valid + 12];
                p->extConfig.u.fs.stickYCenter = (s8)pBuffer[valid + 13];

                DEBUGPrint("0G:  fsaccX = %d,  fsaccY = %d,  fsaccZ = %d\n",
                           p->extConfig.u.fs.accX0g, p->extConfig.u.fs.accY0g,
                           p->extConfig.u.fs.accZ0g);
                DEBUGPrint("1G:  fsaccX = %d,  fsaccY = %d,  fsaccZ = %d\n",
                           p->extConfig.u.fs.accX1g, p->extConfig.u.fs.accY1g,
                           p->extConfig.u.fs.accZ1g);
                DEBUGPrint("FS:  X = %d,  X max = %d,  X min = %d\n",
                           p->extConfig.u.fs.stickXCenter,
                           p->extConfig.u.fs.at_0x04,
                           p->extConfig.u.fs.at_0x02);
                DEBUGPrint("FS:  Y = %d,  Y max = %d,  Y min = %d\n",
                           p->extConfig.u.fs.stickYCenter,
                           p->extConfig.u.fs.at_0x0a,
                           p->extConfig.u.fs.at_0x08);
            }
            break;
        }

        case WPAD_DEV_CLASSIC: {
            p->extConfig.u.cl.at_0x04 = (s8)pBuffer[valid + 0];
            p->extConfig.u.cl.at_0x02 = (s8)pBuffer[valid + 1];
            p->extConfig.u.cl.lStickXCenter = (s8)pBuffer[valid + 2];
            p->extConfig.u.cl.at_0x0a = (s8)pBuffer[valid + 3];
            p->extConfig.u.cl.at_0x08 = (s8)pBuffer[valid + 4];
            p->extConfig.u.cl.lStickYCenter = (s8)pBuffer[valid + 5];
            p->extConfig.u.cl.at_0x10 = (s8)pBuffer[valid + 6];
            p->extConfig.u.cl.at_0x0e = (s8)pBuffer[valid + 7];
            p->extConfig.u.cl.rStickXCenter = (s8)pBuffer[valid + 8];
            p->extConfig.u.cl.at_0x16 = (s8)pBuffer[valid + 9];
            p->extConfig.u.cl.at_0x14 = (s8)pBuffer[valid + 10];
            p->extConfig.u.cl.rStickYCenter = (s8)pBuffer[valid + 11];
            p->extConfig.u.cl.triggerLZero = pBuffer[valid + 12];
            p->extConfig.u.cl.triggerRZero = pBuffer[valid + 13];

            DEBUGPrint("CL:  X = %d,  X max = %d,  X min = %d\n",
                       p->extConfig.u.cl.lStickXCenter,
                       p->extConfig.u.cl.at_0x04, p->extConfig.u.cl.at_0x02);
            DEBUGPrint("CL:  Y = %d,  Y max = %d,  Y min = %d\n",
                       p->extConfig.u.cl.lStickYCenter,
                       p->extConfig.u.cl.at_0x0a, p->extConfig.u.cl.at_0x08);
            DEBUGPrint("CR:  X = %d,  X max = %d,  X min = %d\n",
                       p->extConfig.u.cl.rStickXCenter,
                       p->extConfig.u.cl.at_0x10, p->extConfig.u.cl.at_0x0e);
            DEBUGPrint("CR:  Y = %d,  Y max = %d,  Y min = %d\n",
                       p->extConfig.u.cl.rStickYCenter,
                       p->extConfig.u.cl.at_0x16, p->extConfig.u.cl.at_0x14);
            DEBUGPrint("LR:  L = %d,  R = %d\n", p->extConfig.u.cl.triggerLZero,
                       p->extConfig.u.cl.triggerRZero);
            break;
        }
        }

        p->calibrated = FALSE;
    }

    if (p->cmdBlkCB != NULL) {
        p->cmdBlkCB(chan, p->devType);
        p->cmdBlkCB = NULL;
    }
}

void getExtType(s32 chan, s32 result) {
    WPADCB* p = _wpdcb[chan];
    u8* pBuffer = p->wmReadDataPtr;
    WPADCommandQueue* pQueue = &p->extCmdQueue;

    if (result == WPAD_ERR_OK) {
        _devMode[chan] = pBuffer[0];

        switch (pBuffer[1]) {
        case 0: {
            _devType[chan] = WPAD_DEV_FREESTYLE;
            break;
        }

        case 1: {
            _devType[chan] = WPAD_DEV_CLASSIC;
            break;
        }

        default: {
            _devType[chan] = WPAD_DEV_FUTURE;
            break;
        }
        }

        if (_devType[chan] == WPAD_DEV_CLASSIC &&
            (_devMode[chan] < WPAD_DEV_MODE_CLASSIC_REDUCED ||
             _devMode[chan] > WPAD_DEV_MODE_CLASSIC_STANDARD)) {
            _devType[chan] = WPAD_DEV_NOT_SUPPORTED;
        }

        DEBUGPrint("type : %d\n", _devType[chan]);
        DEBUGPrint("mode : %d\n", _devMode[chan]);

        if (_devType[chan] == WPAD_DEV_FUTURE ||
            _devType[chan] == WPAD_DEV_NOT_SUPPORTED) {
            p->devType = _devType[chan];
            p->devMode = _devMode[chan];

            if (p->extensionCB != NULL) {
                p->extensionCB(chan, p->devType);
            }
        } else if (_devType[chan] == WPAD_DEV_FREESTYLE ||
                   _devType[chan] == WPAD_DEV_CLASSIC) {
            WPADiSendWriteDataCmd(pQueue, 0xAA, WM_REG_EXTENSION_F0,
                                  abortInitExtension);
            WPADiCreateKey(chan);
            WPADiSendWriteData(pQueue, &p->encryptionKey[0], 6,
                               WM_REG_EXTENSION_40, abortInitExtension);
            WPADiSendWriteData(pQueue, &p->encryptionKey[6], 6,
                               WM_REG_EXTENSION_40 + 6, abortInitExtension);
            WPADiSendWriteData(pQueue, &p->encryptionKey[12], 4,
                               WM_REG_EXTENSION_40 + 12, abortInitExtension);
            WPADiSendReadData(pQueue, p->wmReadDataBuf,
                              WM_EXTENSION_CONFIG_SIZE, WM_REG_EXTENSION_CONFIG,
                              p->extensionCB);
        } else {
            WPADiSendWriteDataCmd(pQueue, 0xAA, WM_REG_EXTENSION_F0,
                                  abortInitExtension);
            WPADiCreateKeyFor3rd(chan);
            WPADiSendWriteData(pQueue, &p->encryptionKey[0], 6,
                               WM_REG_EXTENSION_40, abortInitExtension);
            WPADiSendWriteData(pQueue, &p->encryptionKey[6], 6,
                               WM_REG_EXTENSION_40 + 6, abortInitExtension);
            WPADiSendWriteData(pQueue, &p->encryptionKey[12], 4,
                               WM_REG_EXTENSION_40 + 12, abortInitExtension);
            WPADiSendReadData(pQueue, p->wmReadDataBuf,
                              WM_EXTENSION_CONFIG_SIZE, WM_REG_EXTENSION_CONFIG,
                              p->extensionCB);
        }
    } else {
        p->devType = WPAD_DEV_NOT_SUPPORTED;
        p->devMode = WPAD_DEV_MODE_NORMAL;
    }
}

void getGameInfo(s32 chan, s32 result, u8 index) {
    WPADCB* p = _wpdcb[chan];
    u8* pBuffer = p->wmReadDataPtr;
    int i;
    int sum = 0;

    if (result != WPAD_ERR_OK) {
        return;
    }

    for (i = 0; i < (int)offsetof(WPADGameInfo, checksum); i++) {
        sum += pBuffer[i];
    }

    if (pBuffer[offsetof(WPADGameInfo, checksum)] ==
        (u8)(sum + WPAD_CONFIG_BLOCK_CHECKSUM_BIAS)) {
        memcpy(&p->gameInfo, pBuffer, sizeof(WPADGameInfo));
        p->UNK_0x38[index] = WPAD_ERR_OK;
    } else {
        p->UNK_0x38[index] = WPAD_ERR_INVALID;
    }
}

s32 WPADiHIDParser(u8 port, u8* pReport) {
    BOOL enabled;
    s32 result = WPAD_ERR_OK;

    if (pReport[RPT_REPORT_ID] >= RPTID_IN_LO &&
        pReport[RPT_REPORT_ID] <= RPTID_IN_HI) {
        enabled = OSDisableInterrupts();
        __a1_input_reports_array[pReport[RPT_REPORT_ID] - RPTID_IN_LO](port,
                                                                       pReport);
        OSRestoreInterrupts(enabled);

        WPADiExcludeButton(port);
        WPADiCopyOut(port);
    } else {
        result = WPAD_ERR_NO_CONTROLLER;
    }

    return result;
}

static u16 __joinMasked(u16 a, u16 maskA, u16 b, u16 maskB) {
    return (a & maskA) | (b & maskB);
}

static u16 __getButton(const u8* pReport) {
    return __joinMasked(pReport[RPT_BTN0], 0x00FF, pReport[RPT_BTN1] << 8,
                        0xFF00) &
           REPORT_BUTTON_MASK;
}

void __a1_20_status_report(u8 port, u8* pReport) {
    WPADCB* p;
    BOOL enabled;
    BOOL attached;
    WPADStatus* pStatus;
    u8* pBuffer;
    int i;
    WPADExtensionCallback pCallback;

    DEBUGPrint("Received report 20\n");

    enabled = OSDisableInterrupts();
    p = _wpdcb[port];

    if (!p->handshakeFinished) {
        OSRestoreInterrupts(enabled);
        return;
    }

    pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    pBuffer = (u8*)pStatus;
    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    attached = p->wpInfo.attach;

    pStatus->button = __getButton(pReport);

    p->wpInfo.nearempty = (pReport[RPT_BTN0] & 0x80) >> 7;
    p->wpInfo.dpd = (pReport[RPT20_FLAGS] & 0x08) >> 3;
    p->wpInfo.speaker = (pReport[RPT20_FLAGS] & 0x04) >> 2;
    p->wpInfo.attach = (pReport[RPT20_FLAGS] & 0x02) >> 1;
    p->wpInfo.lowBat = pReport[RPT20_FLAGS] & 0x01;
    p->wpInfo.led = (pReport[RPT20_FLAGS] & 0xF0) >> 4;
    p->wpInfo.protocol = 0;
    p->wpInfo.firmware = pReport[RPT20_PROTO_FW] & 0xF0;

    if (pReport[RPT20_BATTERY] >= 0x55) {
        p->wpInfo.battery = 4;
    } else if (pReport[RPT20_BATTERY] >= 0x44) {
        p->wpInfo.battery = 3;
    } else if (pReport[RPT20_BATTERY] >= 0x33) {
        p->wpInfo.battery = 2;
    } else if (pReport[RPT20_BATTERY] >= 0x03) {
        p->wpInfo.battery = 1;
    } else {
        p->wpInfo.battery = 0;
    }

    if (p->wpInfo.attach) {
        if (!attached) {
            DEBUGPrint("initialize attachment\n");

            pCallback = p->extensionCB;
            __initExtension(port);

            p->calibrated = FALSE;
            p->devType = WPAD_DEV_UNKNOWN;
            p->devMode = WPAD_DEV_MODE_NORMAL;

            if (pCallback != NULL) {
                pCallback(port, WPAD_DEV_UNKNOWN);
            }
        } else {
            DEBUGPrint("already initialized\n");
        }
    } else {
        p->devType = WPAD_DEV_CORE;
        p->devMode = WPAD_DEV_MODE_NORMAL;

        WPADiClearQueue(&p->extCmdQueue);
        WPADiSendSetReportType(&p->extCmdQueue, p->dataFormat, NULL);

        if (attached) {
            if (p->extensionCB != NULL) {
                p->extensionCB(port, WPAD_DEV_CORE);
            }
        } else {
            DEBUGPrint("already disconnected\n");
        }
    }

    if (p->wpInfoOut != NULL) {
        memcpy(p->wpInfoOut, &p->wpInfo, sizeof(WPADInfo));
        p->wpInfoOut = NULL;
    }

    if (p->cmdBlkCB != NULL && p->statusReqBusy) {
        p->cmdBlkCB(port, WPAD_ERR_OK);
        p->cmdBlkCB = NULL;
    }

    pStatus->err = WPAD_ERR_COMMUNICATION_ERROR;
    pStatus->dev = p->devType;
    p->statusReqBusy = FALSE;
    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __a1_21_user_data(u8 port, u8* pReport) {
    WPADCB* p;
    BOOL enabled;
    WPADStatus* pStatus;
    u8* pBuffer;
    int i;
    u8 size;
    u8 error;
    u16 address;
    u16 base;
    s16 offset;
    s32 result;

    enabled = OSDisableInterrupts();
    p = _wpdcb[port];

    pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    pBuffer = (u8*)pStatus;
    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    size = (pReport[RPT21_SIZE_ERR] >> 4) + 1;
    error = pReport[RPT21_SIZE_ERR] & 0x0F;
    address = __joinMasked(pReport[RPT21_ADDR0] << 8, 0xFF00,
                           pReport[RPT21_ADDR1], 0x00FF);

    if (error != 0) {
        DEBUGPrint("read error happens!\n");

        p->wmReadHadError = -1;

        if (p->cmdBlkCB != NULL) {
            if (p->extensionCB == NULL || p->extensionCB != p->cmdBlkCB) {
                p->cmdBlkCB(port, WPAD_ERR_TRANSFER);
            }
            p->cmdBlkCB = NULL;
        }

        p->status = WPAD_ERR_OK;
    }

    base = p->wmReadAddress;
    offset = address - base;

    if (address >= base && address <= base + p->wmReadLength) {
        memcpy(p->wmReadDataPtr + offset, &pReport[RPT21_DATA], size);

        if (base + p->wmReadLength == address + size) {
            DEBUGPrint("base addr: %08x\n", p->wmReadAddress);
            DEBUGPrint("length   : %d\n", p->wmReadLength);

            result = p->wmReadHadError < 0 ? (int)WPAD_ERR_TRANSFER :
                     (int)WPAD_ERR_OK;

            if ((p->wmReadAddress == WM_ADDR_MEM_DEV_CONFIG_0 &&
                 p->configIndex == 0) ||
                (p->wmReadAddress == WM_ADDR_MEM_176C && p->configIndex == 1)) {
                getDevConfig(port, result, pStatus, pReport);
            }

            if (p->wmReadAddress == WM_REG_EXTENSION_CONFIG) {
                getExtConfig(port, result);
            }

            if (p->wmReadAddress == WM_REG_EXTENSION_DEV_MODE) {
                getExtType(port, result);
            }

            if (p->wmReadAddress == WM_ADDR_MEM_GAME_INFO_0) {
                getGameInfo(port, result, 0);
            }

            if (p->wmReadAddress == WM_ADDR_MEM_GAME_INFO_1) {
                getGameInfo(port, result, 1);
            }

            if (p->cmdBlkCB != NULL) {
                p->cmdBlkCB(port, result);
                p->cmdBlkCB = NULL;
            }

            p->status = WPAD_ERR_OK;
        }
    } else {
        DEBUGPrint("received data is out of range!\n");
    }

    pStatus->err = WPAD_ERR_COMMUNICATION_ERROR;
    pStatus->dev = p->devType;
    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __a1_22_ack(u8 port, u8* pReport) {
    WPADCB* p;
    BOOL enabled;
    WPADStatus* pStatus;
    u8* pBuffer;
    int i;
    u8 reportID;
    u8 error;
    s32 result;

    enabled = OSDisableInterrupts();

    DEBUGPrint("Received ack!\n");

    p = _wpdcb[port];

    pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    pBuffer = (u8*)pStatus;
    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    reportID = pReport[RPT22_ACKED_RPT_ID];
    error = pReport[RPT22_ERR_CODE];

    DEBUGPrint("ack --> report ID = %02x, error code = %d\n", reportID, error);

    result = error == 0 ? (int)WPAD_ERR_OK : (int)WPAD_ERR_TRANSFER;

    pStatus->err = WPAD_ERR_COMMUNICATION_ERROR;
    pStatus->dev = p->devType;

    if (error != 0) {
        DEBUGPrint("ack error --> report ID = %d, error code = %d\n", reportID,
                   error);
    }

    if (p->lastReportID == reportID) {
        if (p->cmdBlkCB != NULL) {
            p->cmdBlkCB(port, result);
            p->cmdBlkCB = NULL;
        }

        p->status = WPAD_ERR_OK;
    } else {
        DEBUGPrint("invalid ack!\n");
    }

    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __parse_dpd_data(WPADStatus** ppStatus, u8 command, const u8* pData,
                      s32 length) {
    u8 i;
    s16 x;
    u8 y;
    s16 extra;

    if (command == WPAD_DPD_STANDARD) {
        for (i = 0; i < WPAD_MAX_DPD_OBJECTS; i++) {
            if (i * 3 + 2 < length) {
                x = pData[i * 3 + 0];
                y = pData[i * 3 + 1];
                extra = pData[i * 3 + 2];

                (*ppStatus)->obj[i].x = __joinDpdBits(x, (extra & 0x30) << 4);
                (*ppStatus)->obj[i].y =
                    DPD_MAX_Y - __joinDpdBits(y, (extra & 0xC0) << 2);
                (*ppStatus)->obj[i].size = extra & 0x0F;
                (*ppStatus)->obj[i].size =
                    (u8)(PI * ((f32)(*ppStatus)->obj[i].size *
                               (f32)(*ppStatus)->obj[i].size));

                if ((*ppStatus)->obj[i].size == 0 ||
                    (*ppStatus)->obj[i].x == DPD_MAX_X ||
                    (*ppStatus)->obj[i].y == DPD_MAX_Y) {
                    (*ppStatus)->obj[i].x = 0;
                    (*ppStatus)->obj[i].y = DPD_MAX_Y;
                    (*ppStatus)->obj[i].size = 0;
                }

                (*ppStatus)->obj[i].traceId = i;
            } else {
                (*ppStatus)->obj[i].x = 0;
                (*ppStatus)->obj[i].y = DPD_MAX_Y;
                (*ppStatus)->obj[i].size = 0;
                (*ppStatus)->obj[i].traceId = i;
            }
        }
    } else if (command == WPAD_DPD_BASIC) {
        for (i = 0; i < WPAD_MAX_DPD_OBJECTS; i++) {
            x = *(pData + i * 3 - i / 2);
            y = *(pData + i * 3 - i / 2 + 1);
            extra = *(pData + i / 2 * 5 + 2);

            if (i % 2 == 0) {
                (*ppStatus)->obj[i].x = __joinDpdBits(x, (extra & 0x30) << 4);
                (*ppStatus)->obj[i].y =
                    DPD_MAX_Y - __joinDpdBits(y, (extra & 0xC0) << 2);
            } else {
                (*ppStatus)->obj[i].x = __joinDpdBits(x, (extra & 0x03) << 8);
                (*ppStatus)->obj[i].y =
                    DPD_MAX_Y - __joinDpdBits(y, (extra & 0x0C) << 6);
            }

            if ((*ppStatus)->obj[i].x == DPD_MAX_X ||
                (*ppStatus)->obj[i].y == DPD_MAX_Y) {
                (*ppStatus)->obj[i].x = 0;
                (*ppStatus)->obj[i].y = DPD_MAX_Y;
                (*ppStatus)->obj[i].size = 0;
            } else {
                (*ppStatus)->obj[i].size = 12;
            }

            (*ppStatus)->obj[i].traceId = i;
        }
    }
}

static s16 __joinBits(s16 high, int low) {
    return (s16)(high & ~3) | low;
}

static s16 __joinExtBits(s16 high, s16 low) {
    return (s16)(high & ~3) | (low & 3);
}

static s16 __scaleStick(int value) {
    s16 result = value;
    result <<= 2;
    return result;
}

static s16 __joinReducedStick(s16 high, s16 middle, s16 low) {
    return ((high & 0x18) | (s16)(middle & 0x06)) | (low & 0x01);
}

static u8 __joinReducedTrigger(u8 high, u8 low) {
    return (high & 0x18) | (low & 0x07);
}

static void __parseAcc(WPADStatus** ppStatus, WPADCB* p, const u8* pReport) {
    (*ppStatus)->accX =
        __joinBits(pReport[3] << 2, pReport[RPT_BTN0] >> 5 & 3) -
                    p->devConfig.accX0g;
    (*ppStatus)->accY =
        __joinBits(pReport[4] << 2, (s16)((pReport[RPT_BTN1] >> 5 & 1) << 1)) -
                    p->devConfig.accY0g;
    (*ppStatus)->accZ =
        __joinBits(pReport[5] << 2, (s16)((pReport[RPT_BTN1] >> 6 & 1) << 1)) -
                    p->devConfig.accZ0g;
}

static void __swapRxBuffer(WPADCB* p) {
    BOOL enabled = OSDisableInterrupts();
    p->rxBufIndex = !p->rxBufIndex;
    OSRestoreInterrupts(enabled);
}

static inline void __parseFSData(WPADCB* p, const u8* pData) {
    WPADFSStatus* pStatus = (WPADFSStatus*)p->rxBufs[p->rxBufIndex];
    s16 x, y;

    pStatus->fsStickX = pData[0];
    pStatus->fsStickY = pData[1];
    pStatus->fsAccX = __joinExtBits(pData[2] << 2, pData[5] >> 2) -
                      p->extConfig.u.fs.accX0g;
    pStatus->fsAccY = __joinExtBits(pData[3] << 2, pData[5] >> 4) -
                      p->extConfig.u.fs.accY0g;
    pStatus->fsAccZ = __joinExtBits(pData[4] << 2, pData[5] >> 6) -
                      p->extConfig.u.fs.accZ0g;
    pStatus->button |= (~pData[5] & 3) << 13;

    if (!p->calibrated) {
        p->calibrated = TRUE;
        p->extConfig.u.fs.stickXCenter = pStatus->fsStickX;
        p->extConfig.u.fs.stickYCenter = pStatus->fsStickY;
    }

    x = (u8)pStatus->fsStickX - (u8)p->extConfig.u.fs.stickXCenter;
    y = (u8)pStatus->fsStickY - (u8)p->extConfig.u.fs.stickYCenter;

    if (x < -128) {
        pStatus->fsStickX = -128;
    } else if (x > 127) {
        pStatus->fsStickX = 127;
    } else {
        pStatus->fsStickX = x;
    }

    if (y < -128) {
        pStatus->fsStickY = -128;
    } else if (y > 127) {
        pStatus->fsStickY = 127;
    } else {
        pStatus->fsStickY = y;
    }
}

static s16 __clampStick(s16 value) {
    if (value < -512) {
        return -512;
    }
    if (value > 511) {
        return 511;
    }
    return value;
}

static inline void __readCLData(WPADCLStatus** ppStatus, WPADCB* p,
                                const u8* pData, u8 length) {
    switch (p->devMode) {
    case WPAD_DEV_MODE_CLASSIC_REDUCED: {
        *ppStatus = (WPADCLStatus*)p->rxBufs[p->rxBufIndex];
        (*ppStatus)->clLStickX = (s16)((pData[0] & 0x3F) << 4) - 512;
        (*ppStatus)->clLStickY = (s16)((pData[1] & 0x3F) << 4) - 512;
        (*ppStatus)->clRStickX =
            (s16)(__joinReducedStick(pData[0] >> 3, pData[1] >> 5,
                                     pData[2] >> 7)
                  << 5) -
            512;
        (*ppStatus)->clRStickY = (s16)((pData[2] & 0x1F) << 5) - 512;
        (*ppStatus)->clTriggerL =
            __joinReducedTrigger(pData[2] >> 2, pData[3] >> 5) << 3;
        (*ppStatus)->clTriggerR = (pData[3] & 0x1F) << 3;
        (*ppStatus)->clButton = (pData[4] << 8 | pData[5]) ^ 0xFFFF;
        break;
    }

    case WPAD_DEV_MODE_CLASSIC_EXTENDED: {
        *ppStatus = (WPADCLStatus*)p->rxBufs[p->rxBufIndex];
        (*ppStatus)->clLStickX = __joinExtBits(pData[0] << 2, pData[4]) - 512;
        (*ppStatus)->clRStickX =
            __joinExtBits(pData[1] << 2, pData[4] >> 2) - 512;
        (*ppStatus)->clLStickY =
            __joinExtBits(pData[2] << 2, pData[4] >> 4) - 512;
        (*ppStatus)->clRStickY =
            __joinExtBits(pData[3] << 2, pData[4] >> 6) - 512;
        (*ppStatus)->clTriggerL = pData[5];

        if (length > 6) {
            (*ppStatus)->clTriggerR = pData[6];
            (*ppStatus)->clButton = (pData[7] << 8 | pData[8]) ^ 0xFFFF;
        } else {
            (*ppStatus)->clTriggerR = 0;
            (*ppStatus)->clButton = 0;
        }
        break;
    }

    case WPAD_DEV_MODE_CLASSIC_STANDARD: {
        *ppStatus = (WPADCLStatus*)p->rxBufs[p->rxBufIndex];
        (*ppStatus)->clLStickX = __scaleStick(pData[0]) - 512;
        (*ppStatus)->clRStickX = __scaleStick(pData[1]) - 512;
        (*ppStatus)->clLStickY = __scaleStick(pData[2]) - 512;
        (*ppStatus)->clRStickY = __scaleStick(pData[3]) - 512;
        (*ppStatus)->clTriggerL = pData[4];
        (*ppStatus)->clTriggerR = pData[5];

        if (length > 6) {
            (*ppStatus)->clButton = (pData[6] << 8 | pData[7]) ^ 0xFFFF;
        } else {
            (*ppStatus)->clButton = 0;
        }
        break;
    }
    }

}

static inline void __adjustCLStatus(WPADCB* p, WPADCLStatus* pStatus) {
    s16 x, y;

    if (!p->calibrated) {
        p->calibrated = TRUE;
        p->extConfig.u.cl.lStickXCenter = pStatus->clLStickX;
        p->extConfig.u.cl.lStickYCenter = pStatus->clLStickY;
        p->extConfig.u.cl.rStickXCenter = pStatus->clRStickX;
        p->extConfig.u.cl.rStickYCenter = pStatus->clRStickY;
        p->extConfig.u.cl.triggerLZero = pStatus->clTriggerL;
        p->extConfig.u.cl.triggerRZero = pStatus->clTriggerR;
    }

    x = pStatus->clLStickX - p->extConfig.u.cl.lStickXCenter;
    y = pStatus->clLStickY - p->extConfig.u.cl.lStickYCenter;

    if (x < -512) {
        pStatus->clLStickX = -512;
    } else if (x > 511) {
        pStatus->clLStickX = 511;
    } else {
        pStatus->clLStickX = x;
    }

    if (y < -512) {
        pStatus->clLStickY = -512;
    } else if (y > 511) {
        pStatus->clLStickY = 511;
    } else {
        pStatus->clLStickY = y;
    }

    x = pStatus->clRStickX - p->extConfig.u.cl.rStickXCenter;
    y = pStatus->clRStickY - p->extConfig.u.cl.rStickYCenter;

    if (x < -512) {
        pStatus->clRStickX = -512;
    } else if (x > 511) {
        pStatus->clRStickX = 511;
    } else {
        pStatus->clRStickX = x;
    }

    if (y < -512) {
        pStatus->clRStickY = -512;
    } else if (y > 511) {
        pStatus->clRStickY = 511;
    } else {
        pStatus->clRStickY = y;
    }

    x = pStatus->clTriggerL - p->extConfig.u.cl.triggerLZero;
    y = pStatus->clTriggerR - p->extConfig.u.cl.triggerRZero;

    if (x < 0) {
        pStatus->clTriggerL = 0;
    } else {
        pStatus->clTriggerL = x;
    }

    if (y < 0) {
        pStatus->clTriggerR = 0;
    } else {
        pStatus->clTriggerR = y;
    }
}

void __a1_30_data_type(u8 port, u8* pReport) {
    BOOL enabled = OSDisableInterrupts();
    WPADCB* p = _wpdcb[port];
    WPADStatus* pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    u8* pBuffer = (u8*)pStatus;
    int i;

    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }
    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;
    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __a1_31_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatus* pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    u8* pBuffer = (u8*)pStatus;
    int i;

    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    __parseAcc(&pStatus, p, pReport);
    __swapRxBuffer(p);
}

void __a1_32_data_type(u8 port, u8* pReport) {
    WPADCB* p;
    WPADStatus* pStatus;
    WPADCLStatus* pCLStatus;
    BOOL enabled;
    u8* pBuffer;
    int i;

    enabled = OSDisableInterrupts();
    p = _wpdcb[port];

    pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    pBuffer = (u8*)pStatus;
    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_FS_BTN ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    memcpy(checkBuffer, &pReport[RPT32_EXT_OFFSET], RPT32_EXT_LENGTH);
    WPADiDecode(port, &pReport[RPT32_EXT_OFFSET], RPT32_EXT_LENGTH, 0);

    if (p->wpInfo.attach) {
        if (p->devType == WPAD_DEV_FREESTYLE) {
            __parseFSData(p, &pReport[RPT32_EXT_OFFSET]);
        } else if (p->devType == WPAD_DEV_CLASSIC) {
            __readCLData(&pCLStatus, p, &pReport[RPT32_EXT_OFFSET],
                         RPT32_EXT_LENGTH);
            __adjustCLStatus(p, pCLStatus);
        }

        if (memcmp(checkBuffer, checkInvalidData, RPT32_EXT_LENGTH) == 0 &&
            pStatus->err == WPAD_ERR_OK) {
            pStatus->err = WPAD_ERR_CORRUPTED;
        }
    }

    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __a1_33_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatus* pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    u8* pBuffer = (u8*)pStatus;
    int i;

    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC_DPD) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    __parseAcc(&pStatus, p, pReport);
    __parse_dpd_data(&pStatus, p->currentDpdCommand, &pReport[RPT33_DPD_OFFSET],
                     RPT33_DPD_LENGTH);
    __swapRxBuffer(p);
}

void __a1_34_data_type(u8 port, u8* pReport) {}

void __a1_35_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatus* pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    WPADCLStatus* pCLStatus;
    u8* pBuffer = (u8*)pStatus;
    int i;

    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC ||
        p->dataFormat == WPAD_FMT_FS_BTN ||
        p->dataFormat == WPAD_FMT_FS_BTN_ACC ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    __parseAcc(&pStatus, p, pReport);

    memcpy(checkBuffer, &pReport[RPT35_EXT_OFFSET], RPT35_EXT_LENGTH);
    WPADiDecode(port, &pReport[RPT35_EXT_OFFSET], RPT35_EXT_LENGTH, 0);

    if (p->wpInfo.attach) {
        if (p->devType == WPAD_DEV_FREESTYLE) {
            __parseFSData(p, &pReport[RPT35_EXT_OFFSET]);
        } else if (p->devType == WPAD_DEV_CLASSIC) {
            __readCLData(&pCLStatus, p, &pReport[RPT35_EXT_OFFSET],
                         RPT35_EXT_LENGTH);
            __adjustCLStatus(p, pCLStatus);
        }

        if (memcmp(checkBuffer, checkInvalidData, RPT35_EXT_LENGTH) == 0 &&
            pStatus->err == WPAD_ERR_OK) {
            pStatus->err = WPAD_ERR_CORRUPTED;
        }
    }

    __swapRxBuffer(p);
}

void __a1_36_data_type(u8 port, u8* pReport) {
    WPADCB* p;
    WPADStatus* pStatus;
    BOOL enabled;
    u8* pBuffer;
    int i;

    enabled = OSDisableInterrupts();
    p = _wpdcb[port];

    pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    pBuffer = (u8*)pStatus;
    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);
    pStatus->err = WPAD_ERR_INVALID;
    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    memcpy(checkBuffer, &pReport[RPT36_EXT_OFFSET], RPT36_EXT_LENGTH);
    WPADiDecode(port, &pReport[RPT36_EXT_OFFSET], RPT36_EXT_LENGTH, 0);

    if (p->wpInfo.attach) {
        if (memcmp(checkBuffer, checkInvalidData, RPT36_EXT_LENGTH) == 0 &&
            pStatus->err == WPAD_ERR_OK) {
            pStatus->err = WPAD_ERR_CORRUPTED;
        }
    }

    p->rxBufIndex = !p->rxBufIndex;

    OSRestoreInterrupts(enabled);
}

void __a1_37_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatus* pStatus = (WPADStatus*)p->rxBufs[p->rxBufIndex];
    WPADCLStatus* pCLStatus;
    u8* pBuffer = (u8*)pStatus;
    int i;

    for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
        pBuffer[i] = 0;
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC_DPD ||
        p->dataFormat == WPAD_FMT_FS_BTN ||
        p->dataFormat == WPAD_FMT_FS_BTN_ACC ||
        p->dataFormat == WPAD_FMT_FS_BTN_ACC_DPD ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
        p->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = pReport[RPT_BTN0] >> 7 & 1;

    __parseAcc(&pStatus, p, pReport);
    __parse_dpd_data(&pStatus, p->currentDpdCommand, &pReport[RPT37_DPD_OFFSET],
                     RPT37_DPD_LENGTH);

    memcpy(checkBuffer, &pReport[RPT37_EXT_OFFSET], RPT37_EXT_LENGTH);
    WPADiDecode(port, &pReport[RPT37_EXT_OFFSET], RPT37_EXT_LENGTH, 0);

    if (p->wpInfo.attach) {
        if (p->devType == WPAD_DEV_FREESTYLE) {
            __parseFSData(p, &pReport[RPT37_EXT_OFFSET]);
        } else if (p->devType == WPAD_DEV_CLASSIC) {
            __readCLData(&pCLStatus, p, &pReport[RPT37_EXT_OFFSET],
                         RPT37_EXT_LENGTH);
            __adjustCLStatus(p, pCLStatus);
        }

        if (memcmp(checkBuffer, checkInvalidData, RPT37_EXT_LENGTH) == 0 &&
            pStatus->err == WPAD_ERR_OK) {
            pStatus->err = WPAD_ERR_CORRUPTED;
        }
    }

    __swapRxBuffer(p);
}

void __a1_3d_data_type(u8 port, u8* pReport) {}

static s16 __joinAccXYBits(s16 high, s16 low) {
    return (s16)(high & ~3) | (s16)(low & 2);
}

static s16 __joinAccZBits(s16 high, s16 low) {
    return (s16)(high & ~0xFF) | (s16)(low & 0xC0);
}

static s16 __joinAccZLowBits(s16 high, s16 low) {
    return (s16)(high & 0x30) | (s16)(low & 0x0C);
}

static int __joinPixelBits(s16 high, s16 low) {
    return (s16)(high << 8 & 0xFF00) | (low & 0xFF);
}

static inline void __parseDpdEx(WPADStatusEx* pStatus, int index,
                                const u8* pData) {
    DPDObject* pObj = &pStatus->obj[index];
    DPDObjEx* pExp = &pStatus->exp[index];

    pObj->x = __joinDpdBits(pData[0], (pData[2] & 0x30) << 4);
    pObj->y = DPD_MAX_Y - __joinDpdBits(pData[1], (pData[2] & 0xC0) << 2);
    pExp->pixel = __joinPixelBits(pData[7], pData[8]) << 6;
    pExp->radius = pData[2] & 0x0F;

    pExp->range_x1 = (s8)pData[3] == -1 ? 0 : pData[3];
    pExp->range_y1 = (s8)pData[4] == -1 ? 0 : pData[4];
    pExp->range_x2 = (s8)pData[5] == -1 ? 0 : pData[5];
    pExp->range_y2 = (s8)pData[6] == -1 ? 0 : pData[6];
    pExp->range_x1 = pExp->range_x1 << 3;
    pExp->range_y1 = DPD_MAX_Y - (s16)(pExp->range_y1 << 3);
    pExp->range_x2 = pExp->range_x2 << 3;
    pExp->range_y2 = DPD_MAX_Y - (s16)(pExp->range_y2 << 3);

    pObj->size = PI * ((f32)pExp->radius * (f32)pExp->radius);

    if (pObj->size == 0 || pObj->x == DPD_MAX_X || pObj->y == DPD_MAX_Y ||
        pExp->radius == 15) {
        pObj->x = 0;
        pObj->y = DPD_MAX_Y;
        pObj->size = 0;
        pExp->pixel = 0;
        pExp->radius = 0;
    }

    pObj->traceId = index;
}

void __a1_3e_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatusEx* pStatus = (WPADStatusEx*)p->rxBufs[p->rxBufIndex];
    u8* pBuffer = (u8*)pStatus;
    int i;
    BOOL enabled;

    if (!_recv_3e[port] && !_recv_3f[port]) {
        for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
            pBuffer[i] = 0;
        }
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC ||
        p->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = FALSE;

    pStatus->accX = __joinAccXYBits(pReport[3] << 2, pReport[RPT_BTN0] >> 6) -
                    p->devConfig.accX0g;
    pStatus->accZ |=
        __joinAccZBits(pReport[RPT_BTN1] << 3, pReport[RPT_BTN0] << 1);

    __parseDpdEx(pStatus, RPT3E_DPD0, &pReport[RPT3E_DPD0_OFFSET]);
    __parseDpdEx(pStatus, RPT3E_DPD1, &pReport[RPT3E_DPD1_OFFSET]);

    enabled = OSDisableInterrupts();

    _recv_3e[port] = TRUE;

    if (_recv_3e[port] && _recv_3f[port]) {
        pStatus->accZ -= p->devConfig.accZ0g;
        p->rxBufIndex = !p->rxBufIndex;
        _recv_3f[port] = FALSE;
        _recv_3e[port] = FALSE;
    }

    OSRestoreInterrupts(enabled);
}

void __a1_3f_data_type(u8 port, u8* pReport) {
    WPADCB* p = _wpdcb[port];
    WPADStatusEx* pStatus = (WPADStatusEx*)p->rxBufs[p->rxBufIndex];
    u8* pBuffer = (u8*)pStatus;
    int i;
    BOOL enabled;

    if (!_recv_3e[port] && !_recv_3f[port]) {
        for (i = 0; i < (int)RX_BUFFER_SIZE; i++) {
            pBuffer[i] = 0;
        }
    }

    pStatus->button = __getButton(pReport);

    if (p->dataFormat == WPAD_FMT_CORE_BTN ||
        p->dataFormat == WPAD_FMT_CORE_BTN_ACC ||
        p->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED) {
        pStatus->err = WPAD_ERR_OK;
    } else {
        pStatus->err = WPAD_ERR_INVALID;
    }

    pStatus->dev = p->devType;
    p->wpInfo.nearempty = FALSE;

    pStatus->accY = __joinAccXYBits(pReport[3] << 2, pReport[RPT_BTN0] >> 6) -
                    p->devConfig.accY0g;
    pStatus->accZ |=
        __joinAccZLowBits(pReport[RPT_BTN1] >> 1, pReport[RPT_BTN0] >> 3);

    __parseDpdEx(pStatus, RPT3F_DPD2, &pReport[RPT3F_DPD2_OFFSET]);
    __parseDpdEx(pStatus, RPT3F_DPD3, &pReport[RPT3F_DPD3_OFFSET]);

    enabled = OSDisableInterrupts();

    _recv_3f[port] = TRUE;

    if (_recv_3e[port] && _recv_3f[port]) {
        pStatus->accZ -= p->devConfig.accZ0g;
        p->rxBufIndex = !p->rxBufIndex;
        _recv_3f[port] = FALSE;
        _recv_3e[port] = FALSE;
    }

    OSRestoreInterrupts(enabled);
}

void __a1_unused_report(u8 port, u8* pReport) {}
