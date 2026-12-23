#include <revolution/AX.h>
#include <revolution/AXFX.h>
#include <revolution/OS.h>

#include <string.h>

#define CHANNELS 3
#define HISTORY_SIZE 4

// 100 ms
#define DELAY_SIZE (AX_SAMPLE_RATE / 10)

#define TO_FP(x) ((x) << 16)
#define FROM_FP(x) ((x) >> 16)

static BOOL __InitParams(AXFX_CHORUS_EXP* fx);
static void __CalcLFO(s32* pOut, AXFX_CHORUS_EXP_LFO* lfo);

static BOOL __AllocDelay(AXFX_CHORUS_EXP_DELAY* delay) {
    u32 i;

    for (i = 0; i < CHANNELS; i++) {
        delay->line[i] = __AXFXAlloc(delay->size * sizeof(f32));
        if (delay->line[i] == NULL) {
            return FALSE;
        }
    }

    return TRUE;
}

static void __FreeDelay(AXFX_CHORUS_EXP_DELAY* delay) {
    u32 i;

    for (i = 0; i < CHANNELS; i++) {
        if (delay->line[i] != NULL) {
            __AXFXFree(delay->line[i]);
        }

        delay->line[i] = NULL;
    }
}

static BOOL __InitDelay(AXFX_CHORUS_EXP* fx) {
    AXFX_CHORUS_EXP_DELAY* delay = &fx->delay;
    u32 i;

    for (i = 0; i < CHANNELS; i++) {
        if (delay->line[i] == NULL) {
            return FALSE;
        }

        memset(delay->line[i], 0, delay->size * sizeof(f32));
    }

    delay->inPos = 0;
    delay->outPos = TO_FP(delay->size - (u32)(32.0f * fx->delayTime));
    delay->lastPos = delay->outPos;
    delay->sizeFP = TO_FP(delay->size);

    return TRUE;
}

u32 AXFXChorusExpGetMemSize(const AXFX_CHORUS_EXP* fx) {
#pragma unused(fx)

    return CHANNELS * DELAY_SIZE * sizeof(f32);
}

BOOL AXFXChorusExpInit(AXFX_CHORUS_EXP* fx) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    fx->active |= 1;
    fx->delay.size = DELAY_SIZE;

    if (!__AllocDelay(&fx->delay)) {
        AXFXChorusExpShutdown(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    if (!__InitDelay(fx)) {
        AXFXChorusExpShutdown(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    if (!__InitParams(fx)) {
        AXFXChorusExpShutdown(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->active &= ~1;
    OSRestoreInterrupts(enabled);

    return TRUE;
}

BOOL AXFXChorusExpSettings(AXFX_CHORUS_EXP* fx) {
    BOOL enabled;
    BOOL success;

    enabled = OSDisableInterrupts();
    fx->active |= 1;
    AXFXChorusExpShutdown(fx);

    success = AXFXChorusExpInit(fx);
    if (!success) {
        AXFXChorusExpShutdown(fx);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    fx->active |= 2;
    fx->active &= ~1;
    OSRestoreInterrupts(enabled);

    return success;
}

void AXFXChorusExpShutdown(AXFX_CHORUS_EXP* fx) {
    BOOL enabled;

    enabled = OSDisableInterrupts();

    fx->active |= 1;
    __FreeDelay(&fx->delay);

    OSRestoreInterrupts(enabled);
}

void AXFXChorusExpCallback(AXFX_BUFFERUPDATE* update, AXFX_CHORUS_EXP* fx) {
    s32 lfo[AX_SAMPLES_PER_FRAME];
    s32* pBuffer[CHANNELS];
    s32* pBusIn[CHANNELS];
    s32* pBusOut[CHANNELS];
    f32* pCoef;
    f32 input, sum;
    u32 i, j, k;
    s32 pos, diff;
    u32 count, frac, srcPos, histIndex;

    if (fx->active) {
        fx->active &= ~2;
        return;
    }

    pBuffer[0] = update->left;
    pBuffer[1] = update->right;
    pBuffer[2] = update->surround;

    if (fx->busIn != NULL) {
        pBusIn[0] = fx->busIn->left;
        pBusIn[1] = fx->busIn->right;
        pBusIn[2] = fx->busIn->surround;
    }

    if (fx->busOut != NULL) {
        pBusOut[0] = fx->busOut->left;
        pBusOut[1] = fx->busOut->right;
        pBusOut[2] = fx->busOut->surround;
    }

    __CalcLFO(lfo, &fx->lfo);

    for (i = 0; i < AX_SAMPLES_PER_FRAME; i++) {
        pos = fx->delay.outPos + lfo[i];
        if (pos >= (s32)fx->delay.sizeFP) {
            pos -= fx->delay.sizeFP;
        } else if (pos < 0) {
            pos += fx->delay.sizeFP;
        }

        diff = pos - fx->delay.lastPos;
        if (diff < 0) {
            diff += fx->delay.sizeFP;
        }

        count = FROM_FP((u32)diff);
        frac = diff & 0xFFFF;
        srcPos = FROM_FP(fx->delay.lastPos);
        histIndex = fx->histIndex;

        while (count != 0) {
            count--;
            fx->history[0][histIndex] = fx->delay.line[0][srcPos];
            fx->history[1][histIndex] = fx->delay.line[1][srcPos];
            fx->history[2][histIndex] = fx->delay.line[2][srcPos];
            histIndex++;
            histIndex &= HISTORY_SIZE - 1;

            if (++srcPos >= fx->delay.size) {
                srcPos = 0;
            }
        }

        fx->delay.lastPos = pos & ~0xFFFF;
        pCoef = __AXFXGetSrcCoef(frac >> 9 & 0x7F);

        for (k = 0; k < CHANNELS; k++) {
            sum = 0.0f;
            for (j = 0; j < HISTORY_SIZE; j++) {
                sum += pCoef[j] * fx->history[k][histIndex];
                histIndex++;
                histIndex &= HISTORY_SIZE - 1;
            }

            if (fx->busIn != NULL) {
                input = *pBuffer[k] + *pBusIn[k]++;
            } else {
                input = *pBuffer[k];
            }

            fx->delay.line[k][fx->delay.inPos] = input + sum * fx->feedback;
            *pBuffer[k]++ = sum * fx->outGain;

            if (fx->busOut != NULL) {
                *pBusOut[k]++ = sum * fx->sendGain;
            }
        }

        fx->histIndex = histIndex;

        fx->delay.inPos++;
        if (fx->delay.inPos >= fx->delay.size) {
            fx->delay.inPos = 0;
        }

        fx->delay.outPos += TO_FP(1);
        if (fx->delay.outPos >= fx->delay.sizeFP) {
            fx->delay.outPos = 0;
        }
    }
}

static BOOL __InitParams(AXFX_CHORUS_EXP* fx) {
    f32 delay, depth, step;
    f32 add, grad;
    u32 i, j;

    if (fx->delayTime < 0.1f || fx->delayTime > 50.0f) {
        return FALSE;
    }

    if (fx->depth < 0.0f || fx->depth > 1.0f) {
        return FALSE;
    }

    if (fx->rate < 0.1f || fx->rate > 2.0f) {
        return FALSE;
    }

    if (fx->feedback < 0.0f || fx->feedback >= 1.0f) {
        return FALSE;
    }

    if (fx->outGain < 0.0f || fx->outGain > 1.0f) {
        return FALSE;
    }

    if (fx->sendGain < 0.0f || fx->sendGain > 1.0f) {
        return FALSE;
    }

    fx->lfo.table = __AXFXGetLfoSinTable();

    delay = 32.0f * fx->delayTime;
    depth = delay * fx->depth;
    if (depth >= delay) {
        depth -= 1.0f;
        if (depth < 0.0f) {
            depth = 0.0f;
        }
    }

    fx->lfo.depthSamp = 65536.0f * depth;
    fx->lfo.phaseAdd = 65536.0f * (256.0f * fx->rate / AX_SAMPLE_RATE);

    step = AX_SAMPLE_RATE / fx->rate / 256.0f;
    fx->lfo.stepSamp = 65536.0f * step;
    fx->lfo.phase = 0;
    fx->lfo.sign = 0;
    fx->lfo.lastNum = -1;
    fx->lfo.lastValue = 0;
    fx->lfo.grad = 0;
    grad = depth / step;
    fx->lfo.gradFactor = 65536.0f * grad;

    for (i = 0; i < CHANNELS; i++) {
        for (j = 0; j < HISTORY_SIZE; j++) {
            fx->history[i][j] = 0.0f;
        }
    }

    fx->histIndex = 0;

    return TRUE;
}

static void __CalcLFO(s32* pOut, AXFX_CHORUS_EXP_LFO* lfo) {
    s64 value;
    s64 diff;
    s64 factor;
    s32 current;
    u32 num;
    u32 i;

    for (i = 0; i < AX_SAMPLES_PER_FRAME; i++) {
        num = lfo->phase & ~0xFFFF;

        if (num != lfo->lastNum) {
            lfo->lastNum = num;

            num = FROM_FP(num);
            current = lfo->table[num];
            diff = lfo->table[(num + 1) & 0x7F] - current;
            factor = lfo->gradFactor;

            lfo->grad = diff * factor >> 24;
            value = (s64)current * lfo->depthSamp >> 24;
        } else {
            value = lfo->lastValue + lfo->grad;
        }

        lfo->lastValue = value;
        if (lfo->sign >= 1) {
            value = -value;
        }

        lfo->phase += lfo->phaseAdd;
        if (lfo->phase & 0xFF800000) {
            lfo->phase &= 0x007FFFFF;
            lfo->sign ^= 1;
        }

        *pOut++ = value;
    }
}
