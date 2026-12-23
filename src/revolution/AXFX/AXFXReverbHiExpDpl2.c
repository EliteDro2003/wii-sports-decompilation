#include <revolution/AX.h>
#include <revolution/AXFX.h>
#include <revolution/OS.h>

#include <math.h>
#include <string.h>

#define CHANNELS 4
#define EARLY_TAPS 3
#define COMB_FILTERS 3
#define ALLPASS_FILTERS 2

#define EARLY_MODE_MAX 8
#define FUSED_MODE_MAX 7

static BOOL __AllocDelayLine(AXFX_REVERBHI_EXP_DPL2* fx);
static void __BzeroDelayLines(AXFX_REVERBHI_EXP_DPL2* fx);
static void __FreeDelayLine(AXFX_REVERBHI_EXP_DPL2* fx);
static BOOL __InitParams(AXFX_REVERBHI_EXP_DPL2* fx);

static u32 __EarlySizeTable[EARLY_MODE_MAX][EARLY_TAPS] = {
    {157, 479, 829},   {317, 809, 1117},   {479, 941, 1487},
    {641, 1259, 1949}, {797, 1667, 2579},  {967, 1901, 2903},
    {1123, 2179, 3413}, {1279, 2477, 3889},
};

static f32 __EarlyCoefTable[EARLY_MODE_MAX][EARLY_TAPS] = {
    {0.4f, -1.0f, 0.3f},   {0.5f, -0.95f, 0.3f}, {0.6f, -0.9f, 0.3f},
    {0.75f, -0.85f, 0.3f}, {-0.9f, 0.8f, 0.3f},  {-1.0f, 0.7f, 0.3f},
    {-1.0f, 0.7f, 0.3f},   {-1.0f, 0.7f, 0.3f},
};

// Comb filters (3), all-pass filters (2), last all-pass filter by channel (4)
static u32 __FilterSizeTable[FUSED_MODE_MAX]
                            [COMB_FILTERS + ALLPASS_FILTERS + CHANNELS] = {
                                {1789, 1999, 2333, 433, 149, 47, 73, 67, 71},
                                {149, 293, 449, 251, 103, 47, 73, 67, 71},
                                {947, 1361, 1531, 433, 137, 47, 73, 67, 71},
                                {1279, 1531, 1973, 509, 149, 47, 73, 67, 71},
                                {1531, 1847, 2297, 563, 179, 47, 73, 67, 71},
                                {1823, 2357, 2693, 571, 137, 47, 73, 67, 71},
                                {1823, 2357, 2693, 571, 179, 47, 73, 67, 71},
};

u32 AXFXReverbHiExpGetMemSizeDpl2(AXFX_REVERBHI_EXP_DPL2* fx) {
    u32 num;

    num = __EarlySizeTable[EARLY_MODE_MAX - 1][EARLY_TAPS - 1];
    num += (s32)(AX_SAMPLE_RATE * fx->preDelayTimeMax);
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][0];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][1];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][2];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][3];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][4];
    num *= CHANNELS;
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][5];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][6];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][7];
    num += __FilterSizeTable[FUSED_MODE_MAX - 1][8];

    return num * sizeof(f32);
}

BOOL AXFXReverbHiExpInitDpl2(AXFX_REVERBHI_EXP_DPL2* fx) {
    BOOL enabled;
    u32 i;

    enabled = OSDisableInterrupts();

    if (AXGetMode() != AX_OUTPUT_DPL2) {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->active = 1;

    if (fx->preDelayTimeMax < 0.0f) {
        AXFXReverbHiExpShutdownDpl2(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->earlyMaxLength = __EarlySizeTable[EARLY_MODE_MAX - 1][EARLY_TAPS - 1];
    fx->preDelayMaxLength = AX_SAMPLE_RATE * fx->preDelayTimeMax;

    for (i = 0; i < COMB_FILTERS; i++) {
        fx->combMaxLength[i] = __FilterSizeTable[FUSED_MODE_MAX - 1][i];
    }

    for (i = 0; i < ALLPASS_FILTERS; i++) {
        fx->allpassMaxLength[i] =
            __FilterSizeTable[FUSED_MODE_MAX - 1][COMB_FILTERS + i];
    }

    for (i = 0; i < CHANNELS; i++) {
        fx->lastAllpassMaxLength[i] =
            __FilterSizeTable[FUSED_MODE_MAX - 1]
                             [COMB_FILTERS + ALLPASS_FILTERS + i];
    }

    if (!__AllocDelayLine(fx)) {
        AXFXReverbHiExpShutdownDpl2(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    __BzeroDelayLines(fx);

    if (!__InitParams(fx)) {
        AXFXReverbHiExpShutdownDpl2(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->active &= ~1;
    OSRestoreInterrupts(enabled);

    return TRUE;
}

BOOL AXFXReverbHiExpSettingsDpl2(AXFX_REVERBHI_EXP_DPL2* fx) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    fx->active |= 1;
    AXFXReverbHiExpShutdownDpl2(fx);

    if (!AXFXReverbHiExpInitDpl2(fx)) {
        AXFXReverbHiExpShutdownDpl2(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->active |= 2;
    fx->active &= ~1;
    OSRestoreInterrupts(enabled);

    return TRUE;
}

void AXFXReverbHiExpShutdownDpl2(AXFX_REVERBHI_EXP_DPL2* fx) {
    BOOL enabled;

    enabled = OSDisableInterrupts();

    fx->active |= 1;
    __FreeDelayLine(fx);

    OSRestoreInterrupts(enabled);
}

static inline f32 __AllPass(f32* pLine, u32 pos, f32 input, f32 coef) {
    f32 line = pLine[pos];
    f32 value = input + line * coef;
    pLine[pos] = value;
    return line - value * coef;
}

// NOTE: Not matching yet. The line pointers of the second comb filter and of the
// second all-pass filter use another register. Tried: inline functions for each
// filter, hand-unrolled filters with shared and separate pointers, and one
// pointer for all delay lines. match.py permute found nothing better in 6,000
// forms of the other callback in AXFXReverbHiExp.c.
void AXFXReverbHiExpCallbackDpl2(AXFX_BUFFERUPDATE_DPL2* update,
                                 AXFX_REVERBHI_EXP_DPL2* fx) {
    s32* pBuffer[CHANNELS];
    f32 mix[CHANNELS];
    f32 output[CHANNELS];
    s32* pBusIn[CHANNELS];
    s32* pBusOut[CHANNELS];
    f32 input, value, line, sum, early;
    f32 lpfCoef, allpassCoef, lpfGain, fusedGain, crosstalk;
    f32 l, r, ls, rs;
    f32* pLine;
    u32 i, j, k;

    if (fx->active) {
        fx->active &= ~2;
        return;
    }

    pBuffer[0] = update->left;
    pBuffer[1] = update->right;
    pBuffer[2] = update->left_surround;
    pBuffer[3] = update->right_surround;

    if (fx->busIn != NULL) {
        pBusIn[0] = fx->busIn->left;
        pBusIn[1] = fx->busIn->right;
        pBusIn[2] = fx->busIn->left_surround;
        pBusIn[3] = fx->busIn->right_surround;
    }

    if (fx->busOut != NULL) {
        pBusOut[0] = fx->busOut->left;
        pBusOut[1] = fx->busOut->right;
        pBusOut[2] = fx->busOut->left_surround;
        pBusOut[3] = fx->busOut->right_surround;
    }

    lpfGain = 1.0f - fx->lpfCoef;
    lpfCoef = fx->lpfCoef;
    fusedGain = 0.6f * fx->fusedGain;
    crosstalk = 0.333333f * fx->crosstalk;
    allpassCoef = fx->allpassCoef;

    for (i = 0; i < AX_SAMPLES_PER_FRAME; i++) {
        for (k = 0; k < CHANNELS; k++) {
            if (fx->busIn != NULL) {
                input = *pBuffer[k] + *pBusIn[k]++;
            } else {
                input = *pBuffer[k];
            }

            early = fx->earlyLine[k][fx->earlyPos[0]] * fx->earlyCoef[0] +
                    fx->earlyLine[k][fx->earlyPos[1]] * fx->earlyCoef[1] +
                    fx->earlyLine[k][fx->earlyPos[2]] * fx->earlyCoef[2];

            if (fx->preDelayLength != 0) {
                value = fx->preDelayLine[k][fx->preDelayPos];
                fx->preDelayLine[k][fx->preDelayPos] = input;
            } else {
                value = input;
            }

            sum = 0.0f;
            for (j = 0; j < COMB_FILTERS; j++) {
                pLine = fx->combLine[k][j];
                line = pLine[fx->combPos[j]];
                pLine[fx->combPos[j]] = value + line * fx->combCoef[j];
                sum += line;
            }

            for (j = 0; j < ALLPASS_FILTERS; j++) {
                f32* pLine = fx->allpassLine[k][j];
                f32 line = pLine[fx->allpassPos[j]];
                f32 value = sum + line * allpassCoef;
                pLine[fx->allpassPos[j]] = value;
                sum = line - value * allpassCoef;
            }

            sum = lpfGain * sum + lpfCoef * fx->lastLpfOut[k];
            fx->lastLpfOut[k] = sum;
            output[k] =
                __AllPass(fx->lastAllpassLine[k], fx->lastAllpassPos[k],
                          sum, allpassCoef);

            if (++fx->lastAllpassPos[k] >= fx->lastAllpassLength[k]) {
                fx->lastAllpassPos[k] = 0;
            }

            line = output[k];
            line *= fusedGain;
            output[k] = line + early;
        }

        l = output[1] + output[2] + output[3];
        r = output[0] + output[2] + output[3];
        ls = output[0] + output[1] + output[3];
        rs = output[0] + output[1] + output[2];

        mix[0] = output[0] + l * crosstalk;
        mix[1] = output[1] + r * crosstalk;
        mix[2] = output[2] + ls * crosstalk;
        mix[3] = output[3] + rs * crosstalk;

        *pBuffer[0]++ = mix[0] * fx->outGain;
        *pBuffer[1]++ = mix[1] * fx->outGain;
        *pBuffer[2]++ = mix[2] * fx->outGain;
        *pBuffer[3]++ = mix[3] * fx->outGain;

        if (fx->busOut != NULL) {
            *pBusOut[0]++ = mix[0] * fx->sendGain;
            *pBusOut[1]++ = mix[1] * fx->sendGain;
            *pBusOut[2]++ = mix[2] * fx->sendGain;
            *pBusOut[3]++ = mix[3] * fx->sendGain;
        }

        for (j = 0; j < EARLY_TAPS; j++) {
            if (++fx->earlyPos[j] >= fx->earlyLength) {
                fx->earlyPos[j] = 0;
            }
        }

        if (fx->preDelayLength != 0) {
            fx->preDelayPos++;
            if (fx->preDelayPos >= fx->preDelayLength) {
                fx->preDelayPos = 0;
            }
        }

        for (j = 0; j < COMB_FILTERS; j++) {
            if (++fx->combPos[j] >= fx->combLength[j]) {
                fx->combPos[j] = 0;
            }
        }

        for (j = 0; j < ALLPASS_FILTERS; j++) {
            if (++fx->allpassPos[j] >= fx->allpassLength[j]) {
                fx->allpassPos[j] = 0;
            }
        }
    }
}

static BOOL __AllocDelayLine(AXFX_REVERBHI_EXP_DPL2* fx) {
    u32 i, j;

    for (i = 0; i < CHANNELS; i++) {
        fx->earlyLine[i] = __AXFXAlloc(fx->earlyMaxLength * sizeof(f32));
        if (fx->earlyLine[i] == NULL) {
            return FALSE;
        }

        if (fx->preDelayMaxLength != 0) {
            fx->preDelayLine[i] =
                __AXFXAlloc(fx->preDelayMaxLength * sizeof(f32));
            if (fx->preDelayLine[i] == NULL) {
                return FALSE;
            }
        } else {
            fx->preDelayLine[i] = NULL;
        }

        for (j = 0; j < COMB_FILTERS; j++) {
            fx->combLine[i][j] =
                __AXFXAlloc(fx->combMaxLength[j] * sizeof(f32));
            if (fx->combLine[i][j] == NULL) {
                return FALSE;
            }
        }

        for (j = 0; j < ALLPASS_FILTERS; j++) {
            fx->allpassLine[i][j] =
                __AXFXAlloc(fx->allpassMaxLength[j] * sizeof(f32));
            if (fx->allpassLine[i][j] == NULL) {
                return FALSE;
            }
        }

        fx->lastAllpassLine[i] =
            __AXFXAlloc(fx->lastAllpassMaxLength[i] * sizeof(f32));
        if (fx->lastAllpassLine[i] == NULL) {
            return FALSE;
        }
    }

    return TRUE;
}

static void __BzeroDelayLines(AXFX_REVERBHI_EXP_DPL2* fx) {
    u32 i, j;

    for (i = 0; i < CHANNELS; i++) {
        if (fx->earlyLine[i] != NULL) {
            memset(fx->earlyLine[i], 0, fx->earlyMaxLength * sizeof(f32));
        }

        if (fx->preDelayLine[i] != NULL) {
            memset(fx->preDelayLine[i], 0, fx->preDelayMaxLength * sizeof(f32));
        }

        for (j = 0; j < COMB_FILTERS; j++) {
            if (fx->combLine[i][j] != NULL) {
                memset(fx->combLine[i][j], 0,
                       fx->combMaxLength[j] * sizeof(f32));
            }
        }

        for (j = 0; j < ALLPASS_FILTERS; j++) {
            if (fx->allpassLine[i][j] != NULL) {
                memset(fx->allpassLine[i][j], 0,
                       fx->allpassMaxLength[j] * sizeof(f32));
            }
        }

        if (fx->lastAllpassLine[i] != NULL) {
            memset(fx->lastAllpassLine[i], 0,
                   fx->lastAllpassMaxLength[i] * sizeof(f32));
        }
    }
}

static void __FreeDelayLine(AXFX_REVERBHI_EXP_DPL2* fx) {
    u32 i, j;

    for (i = 0; i < CHANNELS; i++) {
        if (fx->earlyLine[i] != NULL) {
            __AXFXFree(fx->earlyLine[i]);
            fx->earlyLine[i] = NULL;
        }

        if (fx->preDelayLine[i] != NULL) {
            __AXFXFree(fx->preDelayLine[i]);
            fx->preDelayLine[i] = NULL;
        }

        for (j = 0; j < COMB_FILTERS; j++) {
            if (fx->combLine[i][j] != NULL) {
                __AXFXFree(fx->combLine[i][j]);
                fx->combLine[i][j] = NULL;
            }
        }

        for (j = 0; j < ALLPASS_FILTERS; j++) {
            if (fx->allpassLine[i][j] != NULL) {
                __AXFXFree(fx->allpassLine[i][j]);
                fx->allpassLine[i][j] = NULL;
            }
        }

        if (fx->lastAllpassLine[i] != NULL) {
            __AXFXFree(fx->lastAllpassLine[i]);
            fx->lastAllpassLine[i] = NULL;
        }
    }
}

static BOOL __InitParams(AXFX_REVERBHI_EXP_DPL2* fx) {
    u32 i;
    f32 exponent;

    if (fx->earlyMode >= EARLY_MODE_MAX) {
        return FALSE;
    }

    if (fx->preDelayTime < 0.0f || fx->preDelayTime > fx->preDelayTimeMax) {
        return FALSE;
    }

    // The last mode of the table is not accepted here
    if (fx->fusedMode >= FUSED_MODE_MAX - 1) {
        return FALSE;
    }

    if (fx->fusedTime < 0.0f) {
        return FALSE;
    }

    if (fx->coloration < 0.0f || fx->coloration > 1.0f) {
        return FALSE;
    }

    if (fx->damping < 0.0f || fx->damping > 1.0f) {
        return FALSE;
    }

    if (fx->crosstalk < 0.0f || fx->crosstalk > 1.0f) {
        return FALSE;
    }

    if (fx->earlyGain < 0.0f || fx->earlyGain > 1.0f) {
        return FALSE;
    }

    if (fx->fusedGain < 0.0f || fx->fusedGain > 1.0f) {
        return FALSE;
    }

    if (fx->outGain < 0.0f || fx->outGain > 1.0f) {
        return FALSE;
    }

    if (fx->sendGain < 0.0f || fx->sendGain > 1.0f) {
        return FALSE;
    }

    fx->earlyLength = __EarlySizeTable[fx->earlyMode][EARLY_TAPS - 1];

    for (i = 0; i < EARLY_TAPS; i++) {
        fx->earlyPos[i] =
            fx->earlyLength - __EarlySizeTable[fx->earlyMode][i];
        fx->earlyCoef[i] =
            0.6f * (fx->earlyGain * __EarlyCoefTable[fx->earlyMode][i]);
    }

    fx->preDelayPos = 0;
    fx->preDelayLength = AX_SAMPLE_RATE * fx->preDelayTime;

    for (i = 0; i < COMB_FILTERS; i++) {
        fx->combPos[i] = 0;
        fx->combLength[i] = __FilterSizeTable[fx->fusedMode][i];

        exponent =
            -3.0f * fx->combLength[i] / (AX_SAMPLE_RATE * fx->fusedTime);
        fx->combCoef[i] = pow(10.0, exponent);
    }

    for (i = 0; i < ALLPASS_FILTERS; i++) {
        fx->allpassPos[i] = 0;
        fx->allpassLength[i] =
            __FilterSizeTable[fx->fusedMode][COMB_FILTERS + i];
    }

    for (i = 0; i < CHANNELS; i++) {
        fx->lastAllpassPos[i] = 0;
        fx->lastAllpassLength[i] =
            __FilterSizeTable[fx->fusedMode]
                             [COMB_FILTERS + ALLPASS_FILTERS + i];
    }

    fx->allpassCoef = fx->coloration;

    fx->lpfCoef = 1.0f - fx->damping;
    if (fx->lpfCoef > 0.95f) {
        fx->lpfCoef = 0.95f;
    }

    for (i = 0; i < CHANNELS; i++) {
        fx->lastLpfOut[i] = 0.0f;
    }

    return TRUE;
}
