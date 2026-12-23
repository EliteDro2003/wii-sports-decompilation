#include <revolution/KPAD.h>
#include <revolution/OS.h>
#include <revolution/version.h>

#include <math.h>
#include <string.h>

/*
 * Names of types, members and locals in this file are guesses. The names of
 * the functions and of the global variables are from the symbol map.
 */

#define KPAD_RING_BUFFER_SIZE 16

#define KPAD_BUTTON_MASK 0xFFFF
#define KPAD_BUTTON_FS_MASK (WPAD_BUTTON_FS_Z | WPAD_BUTTON_FS_C)
#define KPAD_BUTTON_REPEAT 0x80000000
#define KPAD_BUTTON_NONE 0xFFFF

// Button repeat times are in samples (200 per second)
#define KPAD_REPEAT_TIME_NEVER 40000
#define KPAD_REPEAT_TIME_WRAP 20000

// Distance between the two halves of the sensor bar, at a distance of 1m
#define KPAD_OBJ_INTERVAL_SCALE 0.383864f

#define KPAD_DIST_COUNT_MAX 200

typedef struct KPADSample {
    union {
        WPADStatus core;
        WPADFSStatus fs;
        WPADCLStatus cl;
    } u;       // at 0x0
    u8 format; // at 0x36
} KPADSample;

typedef struct KPADObject {
    Vec2 center; // at 0x0
    s8 error;    // at 0x8
    s8 state;    // at 0x9
} KPADObject;

typedef struct KPADWork {
    KPADStatus status; // at 0x0

    f32 posPlayRadius;   // at 0x84
    f32 posSensitivity;  // at 0x88
    f32 horiPlayRadius;  // at 0x8C
    f32 horiSensitivity; // at 0x90
    f32 distPlayRadius;  // at 0x94
    f32 distSensitivity; // at 0x98
    f32 accPlayRadius;   // at 0x9C
    f32 accSensitivity;  // at 0xA0

    f32 distOrg;     // at 0xA4
    Vec2 accNrmHori; // at 0xA8
    Vec2 secNrmHori; // at 0xB0
    Vec2 centerOrg;  // at 0xB8
    f32 posScale;    // at 0xC0

    KPADObject objs[WPAD_MAX_DPD_OBJECTS]; // at 0xC4
    KPADObject selected[2];                // at 0xF4
    s16 numValidObjs;                      // at 0x10C

    u8 ringIndex;                           // at 0x10E
    u8 ringCount;                           // at 0x10F
    KPADSample ring[KPAD_RING_BUFFER_SIZE]; // at 0x110

    f32 secLength;      // at 0x490
    Vec2 secNrm;        // at 0x494
    f32 secDist;        // at 0x49C
    f32 secLengthFar;   // at 0x4A0
    Vec rawAcc;         // at 0x4A4
    Vec2 secHorizon;    // at 0x4B0
    Vec2 accHorizon;    // at 0x4B8
    Vec2 ahCircle;      // at 0x4C0
    u16 ahCircleCount;  // at 0x4C8
    u8 distCount;       // at 0x4CA
    u16 repeatTime;     // at 0x4CC
    u16 repeatNext;     // at 0x4CE
    u16 repeatDelay;    // at 0x4D0
    u16 repeatPulse;    // at 0x4D2
    u16 exRepeatTime;   // at 0x4D4
    u16 exRepeatNext;   // at 0x4D6
    KPADCallback dpdCB; // at 0x4D8

    Vec accScale;   // at 0x4DC
    Vec fsAccScale; // at 0x4E8

    Vec2 frameMin;                     // at 0x4F4
    Vec2 frameMax;                     // at 0x4FC
    f32 distFarScale;                  // at 0x504
    f32 distNearScale;                 // at 0x508
    f32 ahCircleRadiusSq;              // at 0x50C
    f32 distVV1;                       // at 0x510
    f32 distMin;                       // at 0x514
    WPADSamplingCallback samplingCB;   // at 0x518
    u8 readBusy;                       // at 0x51C
    u8 needReset;                      // at 0x51D
    u8 needExReset;                    // at 0x51E
    u8 dpdBusy;                        // at 0x51F
    u8 dpdEnabled;                     // at 0x520
    u8 dpdCommand;                     // at 0x521
    u8 dpdCBStarted;                   // at 0x522
    u8 dpdCBFinished;                  // at 0x523
} KPADWork;

typedef void (*KPADClampFunc)(Vec2* pStick, s32 x, s32 y, s32 min, s32 max);

RVL_LIB_VERSION(KPAD, "Jun  5 2007", "11:27:45", "0x4199_60831");

KPADWork inside_kpads[KPAD_MAX_CONTROLLERS];

f32 idist_org = 1.0f;
Vec2 iaccXY_nrm_hori = {0.0f, -1.0f};
Vec2 isec_nrm_hori = {1.0f, 0.0f};
Vec2 icenter_org = {0.0f, 0.0f};

f32 kp_obj_interval = 0.2f;
f32 kp_acc_horizon_pw = 0.05f;
f32 kp_ah_circle_radius = 0.07f;
f32 kp_ah_circle_pw = 0.06f;
u16 kp_ah_circle_ct = 100;

f32 kp_err_outside_frame = 0.05f;
f32 kp_err_dist_max = 3.0f;
f32 kp_err_dist_speed = 0.04f;
f32 kp_err_first_inpr = 0.9f;
f32 kp_err_next_inpr = 0.9f;
f32 kp_err_acc_inpr = 0.9f;
f32 kp_err_up_inpr = 0.7f;
f32 kp_err_near_pos = 0.1f;

s32 kp_fs_fstick_min = 15;
s32 kp_fs_fstick_max = 71;
s32 kp_cl_stick_min = 60;
s32 kp_cl_stick_max = 308;
s32 kp_cl_trigger_min = 30;
s32 kp_cl_trigger_max = 180;

f32 kp_rm_acc_max = 3.4f;
f32 kp_fs_acc_max = 2.1f;

BOOL kp_stick_clamp_cross = FALSE;
Vec2 Vec2_0 = {0.0f, 0.0f};
f32 kp_err_dist_min;
f32 kp_dist_vv1;

void KPADiSamplingCallback(s32 chan);
void KPADiControlDpdCallback(s32 chan, s32 result);

void KPADSetBtnRepeat(s32 chan, f32 delay_sec, f32 pulse_sec) {
    KPADWork* pWork = &inside_kpads[chan];

    if (pulse_sec) {
        pWork->repeatDelay = 0.5f + 200.0f * delay_sec;
        pWork->repeatPulse = 0.5f + 200.0f * pulse_sec;
    } else {
        pWork->repeatDelay = KPAD_REPEAT_TIME_NEVER;
        pWork->repeatPulse = 0;
    }

    pWork->repeatTime = 0;
    pWork->repeatNext = pWork->repeatDelay;
    pWork->exRepeatTime = 0;
    pWork->exRepeatNext = pWork->repeatDelay;
}

void KPADSetPosParam(s32 chan, f32 playRadius, f32 sensitivity) {
    KPADWork* pWork = &inside_kpads[chan];
    pWork->posPlayRadius = playRadius;
    pWork->posSensitivity = sensitivity;
}

void KPADSetHoriParam(s32 chan, f32 playRadius, f32 sensitivity) {
    KPADWork* pWork = &inside_kpads[chan];
    pWork->horiPlayRadius = playRadius;
    pWork->horiSensitivity = sensitivity;
}

void KPADSetDistParam(s32 chan, f32 playRadius, f32 sensitivity) {
    KPADWork* pWork = &inside_kpads[chan];
    pWork->distPlayRadius = playRadius;
    pWork->distSensitivity = sensitivity;
}

void KPADSetAccParam(s32 chan, f32 playRadius, f32 sensitivity) {
    KPADWork* pWork = &inside_kpads[chan];
    pWork->accPlayRadius = playRadius;
    pWork->accSensitivity = sensitivity;
}

// Stripped from the game, but KPADInit inlines it. The name is a guess.
void KPADSetObjInterval(f32 interval) {
    BOOL enabled = OSDisableInterrupts();

    kp_obj_interval = interval;
    kp_dist_vv1 = kp_err_dist_min = interval / KPAD_OBJ_INTERVAL_SCALE;

    OSRestoreInterrupts(enabled);
}

void reset_kpad(KPADWork* pWork) {
    KPADObject* pObj;

    pWork->needReset = FALSE;

    pWork->frameMin.x = -1.0f + kp_err_outside_frame;
    pWork->frameMax.x = 1.0f - kp_err_outside_frame;
    pWork->frameMin.y = -0.75f + kp_err_outside_frame;
    pWork->frameMax.y = 0.75f - kp_err_outside_frame;

    pWork->distFarScale = 1.0f / kp_err_dist_speed;
    pWork->distNearScale = -1.0f / kp_err_dist_speed;
    pWork->ahCircleRadiusSq = kp_ah_circle_radius * kp_ah_circle_radius;
    pWork->distMin = kp_err_dist_min;
    pWork->distVV1 = kp_dist_vv1;

    pWork->status.hold = pWork->status.trig = pWork->status.release = 0;
    pWork->repeatTime = 0;
    pWork->repeatNext = pWork->repeatDelay;

    pWork->status.dpd_valid_fg = 0;
    pWork->distCount = 0;

    pWork->status.pos = pWork->status.vec = Vec2_0;
    pWork->status.speed = 0.0f;
    pWork->accHorizon.x = 1.0f;
    pWork->accHorizon.y = 0.0f;

    pWork->status.horizon.x = pWork->secHorizon.x = 1.0f;
    pWork->status.horizon.y = pWork->secHorizon.y = 0.0f;
    pWork->status.hori_vec = Vec2_0;
    pWork->status.hori_speed = 0.0f;

    pWork->status.acc_vertical.x = 1.0f;
    pWork->status.acc_vertical.y = 0.0f;

    pWork->status.dist = pWork->distOrg;
    pWork->status.dist_vec = pWork->status.dist_speed = 0.0f;

    pWork->secDist = pWork->distOrg;
    pWork->secLength = pWork->secLengthFar = pWork->distVV1 / pWork->distOrg;
    pWork->secNrm = pWork->secNrmHori;

    pWork->status.acc.x = pWork->status.acc.z = 0.0f;
    pWork->status.acc.y = -1.0f;
    pWork->status.acc_value = 1.0f;
    pWork->status.acc_speed = 0.0f;
    pWork->rawAcc = pWork->status.acc;

    pWork->ahCircle = pWork->accHorizon;
    pWork->ahCircleCount = kp_ah_circle_ct;

    pWork->numValidObjs = 0;

    pObj = &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1];
    do {
        pObj->error = -1;
    } while (--pObj >= pWork->objs);

    pObj = &pWork->selected[1];
    do {
        pObj->error = -1;
    } while (--pObj >= pWork->selected);

    pWork->ringCount = 0;
    pWork->needExReset = TRUE;
}

static void calc_pos_scale(KPADWork* pWork) {
    f32 x = 1.0f;
    f32 y = 0.75f;
    f32 length = sqrtf(x * x + y * y);

    if (pWork->centerOrg.x < 0.0f) {
        x += pWork->centerOrg.x;
    } else {
        x -= pWork->centerOrg.x;
    }

    if (pWork->centerOrg.y < 0.0f) {
        y += pWork->centerOrg.y;
    } else {
        y -= pWork->centerOrg.y;
    }

    pWork->posScale = length / (x < y ? x : y);
}

static void set_sensor_height(KPADWork* pWork, f32 level) {
    pWork->centerOrg.x = 0.0f;
    pWork->centerOrg.y = -level;
    calc_pos_scale(pWork);
}

void KPADSetSensorHeight(s32 chan, f32 level) {
    KPADWork* pWork = &inside_kpads[chan];
    set_sensor_height(pWork, level);
}

// Stripped from the game, but KPADInit inlines it. The name is a guess.
void reset_sensor_height(KPADWork* pWork) {
    if (WPADGetSensorBarPosition() == WPAD_SENSOR_BAR_TOP) {
        set_sensor_height(pWork, 0.2f);
    } else {
        set_sensor_height(pWork, -0.2f);
    }
}

void calc_button_repeat(KPADWork* pWork, u32 devType, u32 numSamples) {
    if (pWork->status.trig || pWork->status.release) {
        pWork->repeatTime = 0;
        pWork->repeatNext = pWork->repeatDelay;

        if (pWork->status.trig && pWork->repeatPulse) {
            pWork->status.hold |= KPAD_BUTTON_REPEAT;
        }
    } else if (pWork->status.hold) {
        pWork->repeatTime += numSamples;
        if (pWork->repeatTime >= KPAD_REPEAT_TIME_NEVER) {
            pWork->repeatTime -= KPAD_REPEAT_TIME_NEVER;
        }

        if (pWork->repeatTime >= pWork->repeatNext) {
            pWork->status.hold |= KPAD_BUTTON_REPEAT;
            pWork->repeatNext += pWork->repeatPulse;

            if (pWork->repeatTime >= KPAD_REPEAT_TIME_WRAP) {
                pWork->repeatTime -= KPAD_REPEAT_TIME_WRAP;
                pWork->repeatNext -= KPAD_REPEAT_TIME_WRAP;
            }
        }
    }

    if (devType == WPAD_DEV_CLASSIC) {
        if (pWork->status.ex_status.cl.trig ||
            pWork->status.ex_status.cl.release) {
            pWork->exRepeatTime = 0;
            pWork->exRepeatNext = pWork->repeatDelay;

            if (pWork->status.ex_status.cl.trig && pWork->repeatPulse) {
                pWork->status.ex_status.cl.hold |= KPAD_BUTTON_REPEAT;
            }
        } else if (pWork->status.ex_status.cl.hold) {
            pWork->exRepeatTime += numSamples;
            if (pWork->exRepeatTime >= KPAD_REPEAT_TIME_NEVER) {
                pWork->exRepeatTime -= KPAD_REPEAT_TIME_NEVER;
            }

            if (pWork->exRepeatTime >= pWork->exRepeatNext) {
                pWork->status.ex_status.cl.hold |= KPAD_BUTTON_REPEAT;
                pWork->exRepeatNext += pWork->repeatPulse;

                if (pWork->exRepeatTime >= KPAD_REPEAT_TIME_WRAP) {
                    pWork->exRepeatTime -= KPAD_REPEAT_TIME_WRAP;
                    pWork->exRepeatNext -= KPAD_REPEAT_TIME_WRAP;
                }
            }
        }
    }
}

void calc_acc_horizon(KPADWork* pWork) {
    f32 length, weight;
    f32 nx, ny;
    f32 x, y;
    f32 dx, dy;

    length = sqrtf(pWork->rawAcc.x * pWork->rawAcc.x +
                   pWork->rawAcc.y * pWork->rawAcc.y);
    if (length == 0.0f || length >= 2.0f) {
        return;
    }

    nx = pWork->rawAcc.x / length;
    ny = pWork->rawAcc.y / length;

    if (length > 1.0f) {
        length = 2.0f - length;
    }
    length *= length * kp_acc_horizon_pw;

    x = pWork->accNrmHori.x * nx + pWork->accNrmHori.y * ny;
    y = pWork->accNrmHori.y * nx - pWork->accNrmHori.x * ny;

    x = pWork->accHorizon.x + length * (x - pWork->accHorizon.x);
    y = pWork->accHorizon.y + length * (y - pWork->accHorizon.y);

    length = sqrtf(x * x + y * y);
    if (length == 0.0f) {
        return;
    }

    pWork->accHorizon.x = x / length;
    pWork->accHorizon.y = y / length;

    pWork->ahCircle.x +=
        kp_ah_circle_pw * (pWork->accHorizon.x - pWork->ahCircle.x);
    pWork->ahCircle.y +=
        kp_ah_circle_pw * (pWork->accHorizon.y - pWork->ahCircle.y);

    dx = pWork->accHorizon.x - pWork->ahCircle.x;
    dy = pWork->accHorizon.y - pWork->ahCircle.y;
    if (dx * dx + dy * dy <= pWork->ahCircleRadiusSq) {
        if (pWork->ahCircleCount != 0) {
            pWork->ahCircleCount--;
        }
    } else {
        pWork->ahCircleCount = kp_ah_circle_ct;
    }
}

void calc_acc_vertical(KPADWork* pWork) {
    f32 lengthSq, length;
    f32 x, y;

    lengthSq = pWork->rawAcc.x * pWork->rawAcc.x +
               pWork->rawAcc.y * pWork->rawAcc.y;
    x = sqrtf(lengthSq);
    y = -pWork->rawAcc.z;

    length = sqrtf(lengthSq + y * y);
    if (length == 0.0f || length >= 2.0f) {
        return;
    }

    x /= length;
    y /= length;

    if (length > 1.0f) {
        length = 2.0f - length;
    }
    length *= length * kp_acc_horizon_pw;

    x = pWork->status.acc_vertical.x +
        length * (x - pWork->status.acc_vertical.x);
    y = pWork->status.acc_vertical.y +
        length * (y - pWork->status.acc_vertical.y);

    length = sqrtf(x * x + y * y);
    if (length == 0.0f) {
        return;
    }

    pWork->status.acc_vertical.x = x / length;
    pWork->status.acc_vertical.y = y / length;
}

static f32 clamp_acc(f32 acc, f32 max) {
    if (acc < 0.0f) {
        max = -max;
        if (acc < max) {
            return max;
        }
    } else if (acc > max) {
        return max;
    }

    return acc;
}

static void calc_acc(KPADWork* pWork, f32* pAcc, f32 acc) {
    f32 weight;
    f32 diff = acc - *pAcc;

    if (diff < 0.0f) {
        weight = -diff;
    } else {
        weight = diff;
    }

    if (weight >= pWork->accPlayRadius) {
        weight = 1.0f;
    } else {
        weight /= pWork->accPlayRadius;
        weight *= weight;
        weight *= weight;
    }

    weight *= pWork->accSensitivity;
    *pAcc += weight * diff;
}

void read_kpad_acc(KPADWork* pWork, KPADSample* pSample) {
    Vec last;

    switch (pSample->format) {
    case WPAD_FMT_CORE_BTN_ACC:
    case WPAD_FMT_CORE_BTN_ACC_DPD:
    case WPAD_FMT_FS_BTN_ACC:
    case WPAD_FMT_FS_BTN_ACC_DPD:
    case WPAD_FMT_CLASSIC_BTN_ACC:
    case WPAD_FMT_CLASSIC_BTN_ACC_DPD: {
        break;
    }

    default: {
        return;
    }
    }

    pWork->rawAcc.x =
        clamp_acc(-pSample->u.core.accX * pWork->accScale.x, kp_rm_acc_max);
    pWork->rawAcc.y =
        clamp_acc(-pSample->u.core.accZ * pWork->accScale.z, kp_rm_acc_max);
    pWork->rawAcc.z =
        clamp_acc(pSample->u.core.accY * pWork->accScale.y, kp_rm_acc_max);

    last = pWork->status.acc;

    calc_acc(pWork, &pWork->status.acc.x, pWork->rawAcc.x);
    calc_acc(pWork, &pWork->status.acc.y, pWork->rawAcc.y);
    calc_acc(pWork, &pWork->status.acc.z, pWork->rawAcc.z);

    pWork->status.acc_value =
        sqrtf(pWork->status.acc.x * pWork->status.acc.x +
              pWork->status.acc.y * pWork->status.acc.y +
              pWork->status.acc.z * pWork->status.acc.z);

    last.x -= pWork->status.acc.x;
    last.y -= pWork->status.acc.y;
    last.z -= pWork->status.acc.z;
    pWork->status.acc_speed =
        sqrtf(last.x * last.x + last.y * last.y + last.z * last.z);

    calc_acc_horizon(pWork);
    calc_acc_vertical(pWork);

    if (pSample->u.core.err != WPAD_ERR_OK ||
        pSample->u.core.dev != WPAD_DEV_FREESTYLE ||
        (pSample->format != WPAD_FMT_FS_BTN_ACC &&
         pSample->format != WPAD_FMT_FS_BTN_ACC_DPD)) {
        return;
    }

    last = pWork->status.ex_status.fs.acc;

    calc_acc(pWork, &pWork->status.ex_status.fs.acc.x,
             clamp_acc(-pSample->u.fs.fsAccX * pWork->fsAccScale.x,
                       kp_fs_acc_max));
    calc_acc(pWork, &pWork->status.ex_status.fs.acc.y,
             clamp_acc(-pSample->u.fs.fsAccZ * pWork->fsAccScale.z,
                       kp_fs_acc_max));
    calc_acc(pWork, &pWork->status.ex_status.fs.acc.z,
             clamp_acc(pSample->u.fs.fsAccY * pWork->fsAccScale.y,
                       kp_fs_acc_max));

    pWork->status.ex_status.fs.acc_value =
        sqrtf(pWork->status.ex_status.fs.acc.x *
                  pWork->status.ex_status.fs.acc.x +
              pWork->status.ex_status.fs.acc.y *
                  pWork->status.ex_status.fs.acc.y +
              pWork->status.ex_status.fs.acc.z *
                  pWork->status.ex_status.fs.acc.z);

    last.x -= pWork->status.ex_status.fs.acc.x;
    last.y -= pWork->status.ex_status.fs.acc.y;
    last.z -= pWork->status.ex_status.fs.acc.z;
    pWork->status.ex_status.fs.acc_speed =
        sqrtf(last.x * last.x + last.y * last.y + last.z * last.z);
}

s8 select_2obj_first(KPADWork* pWork) {
    KPADObject *pObjA, *pObjB;
    KPADObject *pBestA, *pBestB;
    f32 y, x, one, best, zero, dot, scale, dist;
    Vec2 nrm;

    best = kp_err_first_inpr;
    zero = 0.0f;
    one = 1.0f;

    pObjA = pWork->objs;
    do {
        if (pObjA->error != 0) {
            continue;
        }

        pObjB = pObjA + 1;
        do {
            if (pObjB->error != 0) {
                continue;
            }

            x = pObjB->center.x - pObjA->center.x;
            y = pObjB->center.y - pObjA->center.y;
            scale = one / sqrtf(x * x + y * y);
            x *= scale;
            y *= scale;

            nrm.x = pWork->secNrmHori.x * x + pWork->secNrmHori.y * y;
            nrm.y = pWork->secNrmHori.y * x - pWork->secNrmHori.x * y;
            dist = pWork->distVV1 * scale;

            if (dist <= pWork->distMin || dist >= kp_err_dist_max) {
                continue;
            }

            dot = pWork->accHorizon.x * nrm.x + pWork->accHorizon.y * nrm.y;
            if (dot < zero) {
                dot = -dot;
                if (dot > best) {
                    best = dot;
                    pBestA = pObjB;
                    pBestB = pObjA;
                }
            } else {
                if (dot > best) {
                    best = dot;
                    pBestA = pObjA;
                    pBestB = pObjB;
                }
            }
        } while (++pObjB <= &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1]);
    } while (++pObjA < &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1]);

    if (best == kp_err_first_inpr) {
        return 0;
    }

    pWork->selected[0] = *pBestA;
    pWork->selected[1] = *pBestB;
    return 2;
}

s8 select_2obj_continue(KPADWork* pWork) {
    KPADObject *pObjA, *pObjB;
    KPADObject *pBestA, *pBestB;
    f32 best, dot;
    f32 x, y, scale, dist;
    Vec2 nrm;
    BOOL reversed;

    best = 2.0f;

    pObjA = pWork->objs;
    do {
        if (pObjA->error != 0) {
            continue;
        }

        pObjB = pObjA + 1;
        do {
            if (pObjB->error != 0) {
                continue;
            }

            x = pObjB->center.x - pObjA->center.x;
            y = pObjB->center.y - pObjA->center.y;
            dist = 1.0f / sqrtf(x * x + y * y);
            nrm.x = x * dist;
            nrm.y = y * dist;
            dist *= pWork->distVV1;

            if (dist <= pWork->distMin || dist >= kp_err_dist_max) {
                continue;
            }

            dist -= pWork->secDist;
            if (dist < 0.0f) {
                dist *= pWork->distNearScale;
            } else {
                dist *= pWork->distFarScale;
            }
            if (dist >= 1.0f) {
                continue;
            }

            dot = pWork->secNrm.x * nrm.x + pWork->secNrm.y * nrm.y;
            if (dot < 0.0f) {
                dot = -dot;
                reversed = TRUE;
            } else {
                reversed = FALSE;
            }
            if (dot <= kp_err_next_inpr) {
                continue;
            }

            dist += (1.0f - dot) / (1.0f - kp_err_next_inpr);
            if (dist < best) {
                best = dist;
                if (reversed) {
                    pBestA = pObjB;
                    pBestB = pObjA;
                } else {
                    pBestA = pObjA;
                    pBestB = pObjB;
                }
            }
        } while (++pObjB <= &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1]);
    } while (++pObjA < &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1]);

    if (best == 2.0f) {
        return 0;
    }

    pWork->selected[0] = *pBestA;
    pWork->selected[1] = *pBestB;
    return 2;
}

s8 select_1obj_first(KPADWork* pWork) {
    KPADObject* pObj;
    f32 x, y;
    Vec2 left, right;

    x = pWork->secNrmHori.x * pWork->accHorizon.x +
        pWork->secNrmHori.y * pWork->accHorizon.y;
    y = pWork->secNrmHori.y * pWork->accHorizon.x -
        pWork->secNrmHori.x * pWork->accHorizon.y;
    x *= pWork->secLengthFar;
    y *= pWork->secLengthFar;

    pObj = pWork->objs;
    do {
        if (pObj->error != 0) {
            continue;
        }

        left.x = pObj->center.x - x;
        left.y = pObj->center.y - y;
        right.x = pObj->center.x + x;
        right.y = pObj->center.y + y;

        if (left.x <= pWork->frameMin.x || left.x >= pWork->frameMax.x ||
            left.y <= pWork->frameMin.y || left.y >= pWork->frameMax.y) {
            if (right.x > pWork->frameMin.x && right.x < pWork->frameMax.x &&
                right.y > pWork->frameMin.y && right.y < pWork->frameMax.y) {
                pWork->selected[1] = *pObj;
                pWork->selected[0].center = left;
                pWork->selected[0].error = 0;
                pWork->selected[0].state = -1;
                return -1;
            }
        } else {
            if (right.x <= pWork->frameMin.x || right.x >= pWork->frameMax.x ||
                right.y <= pWork->frameMin.y || right.y >= pWork->frameMax.y) {
                pWork->selected[0] = *pObj;
                pWork->selected[1].center = right;
                pWork->selected[1].error = 0;
                pWork->selected[1].state = -1;
                return -1;
            }
        }
    } while (++pObj < &pWork->objs[WPAD_MAX_DPD_OBJECTS]);

    return 0;
}

s8 select_1obj_continue(KPADWork* pWork) {
    KPADObject *pSelected, *pObj;
    KPADObject *pBestSelected, *pBestObj;
    f32 best, dist;
    f32 x, y;

    best = kp_err_near_pos * kp_err_near_pos;

    pSelected = pWork->selected;
    do {
        if (pSelected->error != 0 || pSelected->state != 0) {
            continue;
        }

        pObj = pWork->objs;
        do {
            if (pObj->error != 0) {
                continue;
            }

            x = pSelected->center.x - pObj->center.x;
            y = pSelected->center.y - pObj->center.y;
            dist = x * x + y * y;
            if (dist < best) {
                best = dist;
                pBestSelected = pSelected;
                pBestObj = pObj;
            }
        } while (++pObj < &pWork->objs[WPAD_MAX_DPD_OBJECTS]);
    } while (++pSelected < &pWork->selected[2]);

    if (best == kp_err_near_pos * kp_err_near_pos) {
        return 0;
    }

    *pBestSelected = *pBestObj;

    pWork->secNrm.x = pWork->secNrmHori.x * pWork->accHorizon.x +
                      pWork->secNrmHori.y * pWork->accHorizon.y;
    pWork->secNrm.y = pWork->secNrmHori.y * pWork->accHorizon.x -
                      pWork->secNrmHori.x * pWork->accHorizon.y;
    x = pWork->secLength * pWork->secNrm.x;
    y = pWork->secLength * pWork->secNrm.y;

    if (pBestSelected == &pWork->selected[0]) {
        pWork->selected[1].center.x = pBestSelected->center.x + x;
        pWork->selected[1].center.y = pBestSelected->center.y + y;
        pWork->selected[1].error = 0;
        pWork->selected[1].state = -1;
    } else {
        pWork->selected[0].center.x = pBestSelected->center.x - x;
        pWork->selected[0].center.y = pBestSelected->center.y - y;
        pWork->selected[0].error = 0;
        pWork->selected[0].state = -1;
    }

    if (pWork->status.dpd_valid_fg < 0) {
        return -1;
    }

    return 1;
}

void calc_dpd_variable(KPADWork* pWork, s8 valid) {
    Vec2 pos, vec;
    f32 weight, dist, diff;

    if (valid == 0) {
        pWork->status.dpd_valid_fg = 0;
        return;
    }

    pos.x = pWork->secNrmHori.x * pWork->secNrm.x +
            pWork->secNrmHori.y * pWork->secNrm.y;
    pos.y = pWork->secNrmHori.y * pWork->secNrm.x -
            pWork->secNrmHori.x * pWork->secNrm.y;

    if (pWork->status.dpd_valid_fg == 0) {
        pWork->status.horizon = pos;
        pWork->status.hori_vec = Vec2_0;
        pWork->status.hori_speed = 0.0f;
    } else {
        vec.x = pos.x - pWork->status.horizon.x;
        vec.y = pos.y - pWork->status.horizon.y;
        weight = sqrtf(vec.x * vec.x + vec.y * vec.y);

        if (weight >= pWork->horiPlayRadius) {
            weight = 1.0f;
        } else {
            weight /= pWork->horiPlayRadius;
            weight *= weight;
            weight *= weight;
        }
        weight *= pWork->horiSensitivity;

        vec.x = pWork->status.horizon.x + weight * vec.x;
        vec.y = pWork->status.horizon.y + weight * vec.y;
        weight = sqrtf(vec.x * vec.x + vec.y * vec.y);
        vec.x /= weight;
        vec.y /= weight;

        pWork->status.hori_vec.x = vec.x - pWork->status.horizon.x;
        pWork->status.hori_vec.y = vec.y - pWork->status.horizon.y;
        pWork->status.hori_speed =
            sqrtf(pWork->status.hori_vec.x * pWork->status.hori_vec.x +
                  pWork->status.hori_vec.y * pWork->status.hori_vec.y);
        pWork->status.horizon = vec;
    }

    dist = pWork->distVV1 / pWork->secLength;
    if (pWork->status.dpd_valid_fg == 0) {
        pWork->status.dist = dist;
        pWork->status.dist_vec = 0.0f;
        pWork->status.dist_speed = 0.0f;
    } else {
        diff = dist - pWork->status.dist;
        if (diff < 0.0f) {
            weight = -diff;
        } else {
            weight = diff;
        }

        if (weight >= pWork->distPlayRadius) {
            weight = 1.0f;
        } else {
            weight /= pWork->distPlayRadius;
            weight *= weight;
            weight *= weight;
        }
        weight *= pWork->distSensitivity;

        pWork->status.dist_vec = weight * diff;
        if (pWork->status.dist_vec < 0.0f) {
            pWork->status.dist_speed = -pWork->status.dist_vec;
        } else {
            pWork->status.dist_speed = pWork->status.dist_vec;
        }
        pWork->status.dist += pWork->status.dist_vec;
    }

    {
        f32 nx, ny;

        vec.x =
            0.5f * (pWork->selected[0].center.x + pWork->selected[1].center.x);
        vec.y =
            0.5f * (pWork->selected[0].center.y + pWork->selected[1].center.y);
        nx = pWork->secNrm.x * pWork->secNrmHori.x +
             pWork->secNrm.y * pWork->secNrmHori.y;
        ny = -pWork->secNrm.y * pWork->secNrmHori.x +
             pWork->secNrm.x * pWork->secNrmHori.y;
        pos.x = nx * vec.x - ny * vec.y;
        pos.y = ny * vec.x + nx * vec.y;
        vec.x = pWork->posScale * (pWork->centerOrg.x - pos.x);
        vec.y = pWork->posScale * (pWork->centerOrg.y - pos.y);

        pos.x = -pWork->accNrmHori.y * vec.x + pWork->accNrmHori.x * vec.y;
        pos.y = -pWork->accNrmHori.x * vec.x - pWork->accNrmHori.y * vec.y;
    }

    if (pWork->status.dpd_valid_fg == 0) {
        pWork->status.pos = pos;
        pWork->status.vec = Vec2_0;
        pWork->status.speed = 0.0f;
    } else {
        vec.x = pos.x - pWork->status.pos.x;
        vec.y = pos.y - pWork->status.pos.y;
        weight = sqrtf(vec.x * vec.x + vec.y * vec.y);

        if (weight >= pWork->posPlayRadius) {
            weight = 1.0f;
        } else {
            weight /= pWork->posPlayRadius;
            weight *= weight;
            weight *= weight;
        }
        weight *= pWork->posSensitivity;

        pWork->status.vec.x = weight * vec.x;
        pWork->status.vec.y = weight * vec.y;
        pWork->status.speed =
            sqrtf(pWork->status.vec.x * pWork->status.vec.x +
                  pWork->status.vec.y * pWork->status.vec.y);
        pWork->status.pos.x += pWork->status.vec.x;
        pWork->status.pos.y += pWork->status.vec.y;
    }

    pWork->status.dpd_valid_fg = valid;
}

// NOTE: Not matching yet. Two float registers at the end are swapped: secLength
// is in f3 and distVV1 in f1, ours are the other way round. The local for
// distVV1 is what puts the instructions in the right order. Tried: all
// declaration orders, a local for the length, other statement orders, inline
// helpers for the length and the scaling, and the other 3.0 compilers.
// match.py permute found nothing better in 9,700 forms (two seeds).
void read_kpad_dpd(KPADWork* pWork, KPADSample* pSample) {
    DPDObject* pRaw;
    KPADObject* pDst;
    KPADObject* pClip;
    KPADObject* pObjB;
    KPADObject* pObjA;
    KPADObject* pCount;
    KPADObject* pLast;
    f32 y, x, scale, dist;
    s8 valid;

    if (pSample->format == WPAD_FMT_CORE_BTN_ACC_DPD ||
        pSample->format == WPAD_FMT_FS_BTN_ACC_DPD ||
        pSample->format == WPAD_FMT_CLASSIC_BTN_ACC_DPD) {
        pDst = &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1];
        pRaw = &pSample->u.core.obj[WPAD_MAX_DPD_OBJECTS - 1];
        do {
            if (pRaw->size != 0) {
                pDst->center.x =
                    (1.0f / 512.0f) * pRaw->x - (1023.0f / 1024.0f);
                pDst->center.y =
                    (1.0f / 512.0f) * pRaw->y - (767.0f / 1024.0f);
                pDst->error = 0;
                pDst->state = 0;
            } else {
                pDst->error = -1;
            }

            pRaw--;
        } while (--pDst >= pWork->objs);
    } else {
        pDst = &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1];
        do {
            pDst->error = -1;
        } while (--pDst >= pWork->objs);
    }

    pLast = &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1];
    pClip = pLast;
    do {
        if (pClip->error < 0) {
            continue;
        }

        if (pClip->center.x <= pWork->frameMin.x ||
            pClip->center.x >= pWork->frameMax.x ||
            pClip->center.y <= pWork->frameMin.y ||
            pClip->center.y >= pWork->frameMax.y) {
            pClip->error |= 1;
        }
    } while (--pClip >= pWork->objs);

    pObjA = pWork->objs;
    do {
        if (pObjA->error != 0) {
            continue;
        }

        pObjB = pObjA + 1;
        do {
            if (pObjB->error != 0) {
                continue;
            }

            if (pObjA->center.x == pObjB->center.x &&
                pObjA->center.y == pObjB->center.y) {
                pObjB->error |= 2;
            }
        } while (++pObjB <= pLast);
    } while (++pObjA < pLast);

    pWork->numValidObjs = 0;
    pCount = &pWork->objs[WPAD_MAX_DPD_OBJECTS - 1];
    do {
        if (pCount->error == 0) {
            pWork->numValidObjs++;
        }
    } while (--pCount >= pWork->objs);

    if (pWork->status.acc_vertical.x <= kp_err_up_inpr) {
        goto invalid;
    }

    if (pWork->status.dpd_valid_fg == 2 || pWork->status.dpd_valid_fg == -2) {
        if (pWork->numValidObjs >= 2) {
            valid = select_2obj_continue(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
        if (pWork->numValidObjs >= 1) {
            valid = select_1obj_continue(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
    } else if (pWork->status.dpd_valid_fg == 1 ||
               pWork->status.dpd_valid_fg == -1) {
        if (pWork->numValidObjs >= 2) {
            valid = select_2obj_first(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
        if (pWork->numValidObjs >= 1) {
            valid = select_1obj_continue(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
    } else {
        if (pWork->numValidObjs >= 2) {
            valid = select_2obj_first(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
        if (pWork->numValidObjs == 1) {
            valid = select_1obj_first(pWork);
            if (valid != 0) {
                goto selected;
            }
        }
    }

invalid:
    valid = 0;

selected:
    if (valid != 0) {
        x = pWork->selected[1].center.x - pWork->selected[0].center.x;
        y = pWork->selected[1].center.y - pWork->selected[0].center.y;
        pWork->secLength = sqrtf(x * x + y * y);
        scale = 1.0f / pWork->secLength;
        x *= scale;
        y *= scale;
        dist = pWork->distVV1;
        pWork->secDist = dist * scale;
        pWork->secNrm.x = x;
        pWork->secNrm.y = y;

        pWork->secHorizon.x = pWork->secNrmHori.x * x + pWork->secNrmHori.y * y;
        pWork->secHorizon.y = pWork->secNrmHori.y * x - pWork->secNrmHori.x * y;

        if (pWork->ahCircleCount == 0 &&
            pWork->secHorizon.x * pWork->accHorizon.x +
                pWork->secHorizon.y * pWork->accHorizon.y <=
                kp_err_acc_inpr) {
            pWork->selected[0].error = pWork->selected[1].error = 1;
            valid = 0;
        }

        if (pWork->status.dpd_valid_fg == 2 && valid == 2) {
            if (pWork->distCount == KPAD_DIST_COUNT_MAX) {
                pWork->secLengthFar = pWork->secLength;
            } else {
                pWork->distCount++;
            }
        } else {
            pWork->distCount = 0;
        }
    } else {
        pWork->distCount = 0;
    }

    calc_dpd_variable(pWork, valid);
}

void clamp_stick_circle(Vec2* pStick, s32 x, s32 y, s32 min, s32 max) {
    f32 fx = x;
    f32 fy = y;
    f32 fmin = min;
    f32 fmax = max;
    f32 length = sqrtf(fx * fx + fy * fy);

    if (length <= fmin) {
        pStick->x = pStick->y = 0.0f;
    } else if (length >= fmax) {
        pStick->x = fx / length;
        pStick->y = fy / length;
    } else {
        length = (length - fmin) / (fmax - fmin) / length;
        pStick->x = fx * length;
        pStick->y = fy * length;
    }
}

static void clamp_axis(f32* pOut, s32 value, s32 min, s32 max) {
    if (value <= min) {
        *pOut = 0.0f;
    } else if (value >= max) {
        *pOut = 1.0f;
    } else {
        *pOut = (f32)(value - min) / (f32)(max - min);
    }
}

void clamp_stick_cross(Vec2* pStick, s32 x, s32 y, s32 min, s32 max) {
    f32 length;

    if (x < 0) {
        clamp_axis(&pStick->x, -x, min, max);
        pStick->x = -pStick->x;
    } else {
        clamp_axis(&pStick->x, x, min, max);
    }

    if (y < 0) {
        clamp_axis(&pStick->y, -y, min, max);
        pStick->y = -pStick->y;
    } else {
        clamp_axis(&pStick->y, y, min, max);
    }

    length = pStick->x * pStick->x + pStick->y * pStick->y;
    if (length > 1.0f) {
        length = sqrtf(length);
        pStick->x /= length;
        pStick->y /= length;
    }
}

void read_kpad_stick(KPADWork* pWork, KPADSample* pSample) {
    KPADClampFunc pClamp = clamp_stick_cross;
    KPADEXStatus* pEx = &pWork->status.ex_status;

    if (kp_stick_clamp_cross) {
        pClamp = clamp_stick_circle;
    }

    if (pSample->u.core.dev == WPAD_DEV_FREESTYLE &&
        (pSample->format == WPAD_FMT_FS_BTN ||
         pSample->format == WPAD_FMT_FS_BTN_ACC ||
         pSample->format == WPAD_FMT_FS_BTN_ACC_DPD)) {
        if (pWork->needExReset) {
            pWork->needExReset = FALSE;
            pEx->fs.stick = Vec2_0;
            pEx->fs.acc.x = pEx->fs.acc.z = 0.0f;
            pEx->fs.acc.y = -1.0f;
            pEx->fs.acc_value = 1.0f;
            pEx->fs.acc_speed = 0.0f;
        }

        pClamp(&pEx->fs.stick, pSample->u.fs.fsStickX, pSample->u.fs.fsStickY,
               kp_fs_fstick_min, kp_fs_fstick_max);
    } else if (pSample->u.core.dev == WPAD_DEV_CLASSIC &&
               (pSample->format == WPAD_FMT_CLASSIC_BTN ||
                pSample->format == WPAD_FMT_CLASSIC_BTN_ACC ||
                pSample->format == WPAD_FMT_CLASSIC_BTN_ACC_DPD)) {
        if (pWork->needExReset) {
            pWork->needExReset = FALSE;
            pEx->cl.lstick = Vec2_0;
            pEx->cl.rstick = Vec2_0;
            pEx->cl.ltrigger = pEx->cl.rtrigger = 0.0f;
            pEx->cl.hold = pEx->cl.trig = pEx->cl.release = 0;
            pWork->exRepeatTime = 0;
            pWork->exRepeatNext = pWork->repeatDelay;
        }

        pClamp(&pEx->cl.lstick, pSample->u.cl.clLStickX,
               pSample->u.cl.clLStickY, kp_cl_stick_min, kp_cl_stick_max);
        pClamp(&pEx->cl.rstick, pSample->u.cl.clRStickX,
               pSample->u.cl.clRStickY, kp_cl_stick_min, kp_cl_stick_max);

        clamp_axis(&pEx->cl.ltrigger, pSample->u.cl.clTriggerL,
                   kp_cl_trigger_min, kp_cl_trigger_max);
        clamp_axis(&pEx->cl.rtrigger, pSample->u.cl.clTriggerR,
                   kp_cl_trigger_min, kp_cl_trigger_max);
    }
}

s32 KPADRead(s32 chan, KPADStatus* pSamples, s32 numSamples) {
    KPADWork* pWork = &inside_kpads[chan];
    KPADSample* pRaw;
    KPADSample* pScanRaw;
    KPADStatus* pScan;
    u32 scanCount;
    KPADStatus* pStatus;
    KPADSample latest;
    BOOL enabled;
    s32 result = 0;
    s32 err;
    s32 ringCount;
    s32 index;
    u32 count;
    u32 devType;
    u32 hold, coreHold, clHold;
    u32 last;

    enabled = OSDisableInterrupts();
    if (pWork->readBusy) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    pWork->readBusy = TRUE;

    err = WPADProbe(chan, NULL);
    if (err == WPAD_ERR_NO_CONTROLLER && pWork->dpdCB != NULL &&
        pWork->dpdCBStarted && !pWork->dpdCBFinished) {
        KPADiControlDpdCallback(chan, WPAD_ERR_OK);
    }
    OSRestoreInterrupts(enabled);

    if (pWork->needReset) {
        pWork->status.wpad_err = err;
        reset_kpad(pWork);
    }

    WPADSetSamplingCallback(chan, KPADiSamplingCallback);

    if (pWork->ringCount == 0 || pSamples == NULL || numSamples == 0) {
        goto finish;
    }

    enabled = OSDisableInterrupts();

    ringCount = pWork->ringCount;
    result = ringCount;
    if ((u32)result > (u32)numSamples) {
        result = numSamples;
    }
    pWork->ringCount = 0;

    count = result;
    pStatus = pSamples + count;

    index = pWork->ringIndex - result;
    if (index < 0) {
        index += KPAD_RING_BUFFER_SIZE;
    }

    pStatus--;
    while (--count != 0) {
        pStatus--;
        *(KPADSample*)pStatus = pWork->ring[index];
        if (++index >= KPAD_RING_BUFFER_SIZE) {
            index = 0;
        }
    }
    latest = pWork->ring[index];

    OSRestoreInterrupts(enabled);

    {
        WPADAccGravityUnit core = {1, 1, 1};
        WPADAccGravityUnit fs = {1, 1, 1};

        WPADGetAccGravityUnit(chan, WPAD_ACC_GRAVITY_UNIT_CORE, &core);
        if (core.x * core.y * core.z != 0) {
            pWork->accScale.x = 1.0f / core.x;
            pWork->accScale.y = 1.0f / core.y;
            pWork->accScale.z = 1.0f / core.z;
        } else {
            pWork->accScale.x = 0.01f;
            pWork->accScale.y = 0.01f;
            pWork->accScale.z = 0.01f;
        }

        WPADGetAccGravityUnit(chan, WPAD_ACC_GRAVITY_UNIT_FS, &fs);
        if (fs.x * fs.y * fs.z != 0) {
            pWork->fsAccScale.x = 1.0f / fs.x;
            pWork->fsAccScale.y = 1.0f / fs.y;
            pWork->fsAccScale.z = 1.0f / fs.z;
        } else {
            pWork->fsAccScale.x = 0.005f;
            pWork->fsAccScale.y = 0.005f;
            pWork->fsAccScale.z = 0.005f;
        }
    }

    hold = coreHold = clHold = KPAD_BUTTON_NONE;
    devType = WPAD_DEV_NOT_FOUND;

    pScan = pSamples + result;
    pScan--;
    scanCount = result;
    do {
        pScan--;
        if (scanCount > 1) {
            pScanRaw = (KPADSample*)pScan;
        } else {
            pScanRaw = &latest;
        }

        switch (pScanRaw->u.core.err) {
        case WPAD_ERR_OK: {
            devType = pScanRaw->u.core.dev;
            if (devType == WPAD_DEV_FREESTYLE) {
                coreHold = pScanRaw->u.core.button;
                clHold = 0;
            } else if (devType == WPAD_DEV_CLASSIC) {
                clHold = pScanRaw->u.cl.clButton;
                coreHold = 0;
            } else {
                clHold = 0;
                coreHold = 0;
            }
        }
        // FALL THROUGH
        case WPAD_ERR_CORRUPTED:
        case WPAD_ERR_COMMUNICATION_ERROR: {
            hold = pScanRaw->u.core.button;
            break;
        }
        }
    } while (--scanCount != 0);

    if (hold == KPAD_BUTTON_NONE) {
        do {
            memcpy(pSamples, &pWork->status, sizeof(KPADStatus));
            pSamples++;
        } while (--result != 0);
        goto finish;
    }

    if (coreHold == KPAD_BUTTON_NONE) {
        coreHold = pWork->status.hold;
    }
    if (clHold == KPAD_BUTTON_NONE) {
        clHold = pWork->status.ex_status.cl.hold;
    }

    last = pWork->status.hold & KPAD_BUTTON_MASK;
    pWork->status.hold = (hold & (KPAD_BUTTON_MASK & ~KPAD_BUTTON_FS_MASK)) |
                         (coreHold & KPAD_BUTTON_FS_MASK);
    pWork->status.trig = pWork->status.hold ^ last;
    pWork->status.release = pWork->status.trig;
    pWork->status.trig &= pWork->status.hold;
    pWork->status.release &= last;

    if (devType == WPAD_DEV_CLASSIC) {
        last = pWork->status.ex_status.cl.hold & KPAD_BUTTON_MASK;
        pWork->status.ex_status.cl.hold = clHold & KPAD_BUTTON_MASK;
        pWork->status.ex_status.cl.trig =
            pWork->status.ex_status.cl.hold ^ last;
        pWork->status.ex_status.cl.release = pWork->status.ex_status.cl.trig;
        pWork->status.ex_status.cl.trig &= pWork->status.ex_status.cl.hold;
        pWork->status.ex_status.cl.release &= last;
    }

    calc_button_repeat(pWork, devType, ringCount);

    pStatus = pSamples + result;
    pStatus--;
    count = result;
    do {
        pStatus--;
        if (count > 1) {
            pRaw = (KPADSample*)pStatus;
        } else {
            pRaw = &latest;
        }

        pWork->status.wpad_err = pRaw->u.core.err;

        if (pWork->status.dev_type != pRaw->u.core.dev &&
            (pRaw->u.core.err == WPAD_ERR_OK ||
             pRaw->u.core.err == WPAD_ERR_NO_CONTROLLER ||
             pRaw->u.core.err == WPAD_ERR_COMMUNICATION_ERROR)) {
            pWork->status.dev_type = pRaw->u.core.dev;
            pWork->needExReset = TRUE;
        }

        pWork->status.data_format = pRaw->format;

        switch (pRaw->u.core.err) {
        case WPAD_ERR_OK: {
            read_kpad_stick(pWork, pRaw);
        }
        // FALL THROUGH
        case WPAD_ERR_CORRUPTED: {
            read_kpad_acc(pWork, pRaw);
            read_kpad_dpd(pWork, pRaw);
            break;
        }

        default: {
            pWork->status.dpd_valid_fg = 0;
            break;
        }
        }

        pStatus[1] = pWork->status;
    } while (--count != 0);

finish:
    pWork->readBusy = FALSE;
    return result;
}

// Stripped from the game, but KPADInit inlines it. The name is a guess.
void reset_all(void) {
    KPADWork* pWork = &inside_kpads[KPAD_MAX_CONTROLLERS - 1];
    s32 i = KPAD_MAX_CONTROLLERS - 1;

    do {
        WPADControlMotor(i, WPAD_MOTOR_STOP);
        pWork->needReset = TRUE;
        pWork--;
    } while (--i >= 0);
}

void KPADInit(void) {
    KPADWork* pWork;
    s32 i;
    u32 j;

    WPADInit();
    while (WPADGetStatus() != WPAD_LIB_STATUS_3) {
        ;
    }

    memset(inside_kpads, 0, sizeof(inside_kpads));

    kp_err_dist_max = 1.0f + WPADGetDpdSensitivity();

    pWork = inside_kpads;
    i = 0;
    do {
        pWork->dpdEnabled = TRUE;
        pWork->dpdCommand = WPAD_DPD_DISABLE;
        pWork->status.dev_type = WPAD_DEV_NOT_FOUND;
        pWork->status.data_format = WPAD_FMT_CORE_BTN;

        pWork->distOrg = idist_org;
        pWork->accNrmHori = iaccXY_nrm_hori;
        pWork->secNrmHori = isec_nrm_hori;
        pWork->centerOrg = icenter_org;
        calc_pos_scale(pWork);

        pWork->posPlayRadius = pWork->horiPlayRadius = pWork->distPlayRadius =
            pWork->accPlayRadius = 0.0f;
        pWork->posSensitivity = pWork->horiSensitivity =
            pWork->distSensitivity = pWork->accSensitivity = 1.0f;

        pWork->repeatDelay = KPAD_REPEAT_TIME_NEVER;
        pWork->repeatPulse = 0;
        pWork->repeatTime = 0;
        pWork->repeatNext = KPAD_REPEAT_TIME_NEVER;
        pWork->exRepeatTime = 0;
        pWork->exRepeatNext = KPAD_REPEAT_TIME_NEVER;

        reset_sensor_height(pWork);

        j = 0;
        do {
            pWork->ring[j].u.core.err = WPAD_ERR_NO_CONTROLLER;
        } while (++j < KPAD_RING_BUFFER_SIZE);

        pWork++;
    } while (++i < KPAD_MAX_CONTROLLERS);

    KPADSetObjInterval(kp_obj_interval);

    reset_all();

    OSRegisterVersion(__KPADVersion);
}

void KPADDisableDPD(s32 chan) {
    inside_kpads[chan].dpdEnabled = FALSE;
}

void KPADEnableDPD(s32 chan) {
    inside_kpads[chan].dpdEnabled = TRUE;
}

void KPADSetControlDpdCallback(s32 chan, KPADCallback cb) {
    BOOL enabled = OSDisableInterrupts();
    inside_kpads[chan].dpdCB = cb;
    OSRestoreInterrupts(enabled);
}

void KPADiSamplingCallback(s32 chan) {
    // DPD command and data format, without and with DPD
    static u8 table[][2] = {
        {WPAD_DPD_DISABLE, WPAD_FMT_CORE_BTN_ACC},
        {WPAD_DPD_STANDARD, WPAD_FMT_CORE_BTN_ACC_DPD},
        {WPAD_DPD_DISABLE, WPAD_FMT_FS_BTN_ACC},
        {WPAD_DPD_BASIC, WPAD_FMT_FS_BTN_ACC_DPD},
        {WPAD_DPD_DISABLE, WPAD_FMT_CLASSIC_BTN_ACC},
        {WPAD_DPD_BASIC, WPAD_FMT_CLASSIC_BTN_ACC_DPD},
    };

    KPADWork* pWork = &inside_kpads[chan];
    KPADSample* pSample;
    s32 devType;
    u32 index;
    u8 command;

    if (WPADProbe(chan, &devType) == WPAD_ERR_NO_CONTROLLER) {
        goto finish;
    }

    index = pWork->ringIndex;
    if (index >= KPAD_RING_BUFFER_SIZE) {
        index = 0;
    }

    pSample = &pWork->ring[index];
    WPADRead(chan, &pSample->u.core);
    pSample->format = WPADGetDataFormat(chan);

    pWork->ringIndex = index + 1;
    if (pWork->ringCount < KPAD_RING_BUFFER_SIZE) {
        pWork->ringCount++;
    }

    switch (devType) {
    case WPAD_DEV_CORE:
    case WPAD_DEV_FUTURE:
    case WPAD_DEV_NOT_SUPPORTED:
    case WPAD_DEV_UNKNOWN: {
        index = 0;
        break;
    }

    case WPAD_DEV_FREESTYLE: {
        index = 2;
        break;
    }

    case WPAD_DEV_CLASSIC: {
        index = 4;
        break;
    }

    default: {
        goto finish;
    }
    }

    if (pWork->dpdEnabled) {
        index++;
    }

    command = WPADIsDpdEnabled(chan) ? pWork->dpdCommand : WPAD_DPD_DISABLE;

    if (command != table[index][0]) {
        if (pWork->dpdCB != NULL && !pWork->dpdCBStarted) {
            pWork->dpdCBStarted = TRUE;
            pWork->dpdCB(chan, 0);
            pWork->dpdCBFinished = FALSE;
        }

        if (!pWork->dpdBusy) {
            pWork->dpdBusy = TRUE;
            if (WPADControlDpd(chan, table[index][0],
                               KPADiControlDpdCallback) == WPAD_ERR_OK) {
                pWork->dpdCommand = table[index][0];
            }
        }
    } else if (pSample->format != table[index][1]) {
        WPADSetDataFormat(chan, table[index][1]);
    }

finish:
    if (pWork->samplingCB != NULL) {
        pWork->samplingCB(chan);
    }
}

void KPADiControlDpdCallback(s32 chan, s32 result) {
    KPADWork* pWork = &inside_kpads[chan];

    if (result == WPAD_ERR_OK && pWork->dpdCB != NULL &&
        !pWork->dpdCBFinished) {
        pWork->dpdCBFinished = TRUE;
        pWork->dpdCB(chan, 1);
        pWork->dpdCBStarted = FALSE;
    }

    pWork->dpdBusy = FALSE;
}
