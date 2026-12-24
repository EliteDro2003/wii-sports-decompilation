#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceActor.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <cstdio>
#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
//
// This unit is compiled with deferred inlining, so the functions are defined
// in reverse address order.

// Maps an input range onto an output range
struct RPBowRangeMap {
    f32 inMin;  // at 0x0
    f32 inMax;  // at 0x4
    f32 outMin; // at 0x8
    f32 outMax; // at 0xC
};

struct RPBowAngleMaps {
    RPBowRangeMap negative; // at 0x0
    RPBowRangeMap positive; // at 0x10
};

extern "C" void RPBowAccAnalyzerResetThrow(RPBowAccAnalyzer* pSwing);
extern "C" void RPBowRemoteResetHoldB(void* pController);

// The second sound object at 0x530 of the aim state. Its vtable pointer
// sits at 0x78, after the data of its first base.
class RPBowAimSeObject {
public:
    u8 _00[0x78];

    virtual void Slot08() = 0;
    virtual void Slot0C() = 0;
    virtual void Slot10() = 0;
    virtual void Slot14() = 0;
    virtual void Slot18() = 0;
    virtual void Slot1C() = 0;
    virtual void Slot20() = 0;
    virtual void Slot24() = 0;
    virtual void Slot28() = 0;
    virtual void Slot2C() = 0;
    virtual void Slot30() = 0;
    virtual void Slot34() = 0;
    virtual void Slot38() = 0;
    virtual void Slot3C() = 0;
    virtual void Slot40() = 0;
    virtual void Slot44() = 0;
    virtual void SetPosition(const nw4r::math::VEC3& rPos) = 0; // at 0x48
    virtual void Slot4C() = 0;
    virtual void Slot50() = 0;
    virtual void Slot54() = 0;
    virtual void Slot58() = 0;
    virtual void Slot5C() = 0;
    virtual void StopSe(u32 id, int frames) = 0; // at 0x60

    u8 _7C[0x4];
    u32 playerFlag; // at 0x80
};

// The ball holder at 0x520 of the aim state
struct RPBowAimHolder {
    u8 _00[0x38];
    f32 power; // at 0x38
    bool weak;   // at 0x3C
    bool active; // at 0x3D

    void SetSwing(f32 newPower, bool isWeak, bool isActive) {
        power = newPower;
        weak = isWeak;
        active = isActive;
    }
};

// The tuning values of the throw. The offsets are those in the aim state.
struct RPBowAimParam {
    f32 curveScale;                  // at 0x4
    f32 curveLow;                    // at 0x8
    f32 curveHigh;                   // at 0xC
    u8 _10[0x440];
    f32 field_0x450;                 // at 0x450
    f32 moveStep;                    // at 0x454
    f32 turnStep;                    // at 0x458
    f32 fastMoveStep;                // at 0x45C
    f32 fastTurnStep;                // at 0x460
    f32 sensitivity;                 // at 0x464
    f32 swingScale;                  // at 0x468
    f32 moveLimit;                   // at 0x46C
    f32 turnLimit;                   // at 0x470
    f32 field_0x474;                 // at 0x474
    f32 minSpeed;                    // at 0x478
    f32 maxSpeedRatio;               // at 0x47C
    nw4r::math::VEC3 spinAxis;       // at 0x480
    nw4r::math::VEC3 spinBase;       // at 0x48C
    bool debugDraw;                  // at 0x498
    f32 field_0x49C;                 // at 0x49C
    f32 field_0x4A0;                 // at 0x4A0
    f32 field_0x4A4;                 // at 0x4A4
    f32 field_0x4A8;                 // at 0x4A8
    int areaFrames;                  // at 0x4AC
    f32 field_0x4B0;                 // at 0x4B0
    RPBowAngleMaps angleMaps;        // at 0x4B4
    f32 liftScale;                   // at 0x4D4
    int holdFrames;                  // at 0x4D8
    f32 speedBlend;                  // at 0x4DC
    f32 laneHalfWidth;               // at 0x4E0
    f32 aimOffset;                   // at 0x4E4
};
// The part of the aim state that is cleared before every throw
struct RPBowAimWork {
    f32 aimDepth;      // at 0x4E8
    f32 rotation;      // at 0x4EC
    f32 position;      // at 0x4F0
    int turnMode;      // at 0x4F4
    u8 locked;         // at 0x4F8
    u8 thrown;         // at 0x4F9
    u8 released;       // at 0x4FA
    u8 spinSet;        // at 0x4FB
    u8 _4FC;
    u8 speedSet;       // at 0x4FD
    bool leftHanded;   // at 0x4FE
    u8 _4FF;
    f32 center;        // at 0x500
    int judge;         // at 0x504
    int hitSide;       // at 0x508
    bool fast;         // at 0x50C
    u8 _50D[0x3];
    int idleFrames;    // at 0x510
    u8 blocked;        // at 0x514
    u8 curve;          // at 0x515
    u8 _516[0x2];
};

// The aim state of the throw (same layout as BowlerContext)
struct RPBowAimState {
    u8 _00[0x4];
    RPBowAimParam param;           // at 0x4
    RPBowAimWork work;             // at 0x4E8
    RPBowAccAnalyzer* pSwing;         // at 0x518
    RPBowLane* pLane;              // at 0x51C
    RPBowAimHolder* pHolder;       // at 0x520
    void* pController;             // at 0x524
    u8 _528[0x4];
    RPBowSequenceActor* pSePlayer; // at 0x52C
    RPBowAimSeObject* pSeObject;   // at 0x530
    f32 field_0x534;               // at 0x534
};

extern "C" u32 RPBowRemoteGetChannelFlag(void* pController);

// Plays a system sound through the remote speakers. This uses the
// "unsigned int" startSound overload (at 0xB8), which the shared
// startSystemSeWithRemote does not, and the system handle is private, so it
// is reached by its offset.
static inline void StartAimSe(unsigned int id, u32 playerFlag) {
    RPSndAudioMgr* pMgr = RPSndAudioMgr::GetInstance();
    nw4r::snd::SoundHandle* pHandle =
        reinterpret_cast<nw4r::snd::SoundHandle*>(
            reinterpret_cast<u8*>(pMgr) + 0x928);
    if (pMgr->startSound(pHandle, id)) {
        pMgr->setRemote(playerFlag);
    }
}
extern "C" bool RPBowRemoteIsTriggerAimMode(void* pController);
extern "C" bool RPBowRemoteIsHoldLeft(void* pController);
extern "C" bool RPBowRemoteIsHoldRight(void* pController);
extern "C" bool RPBowRemoteIsTriggerUp(void* pController);
extern "C" bool RPBowRemoteIsTriggerB(void* pController);
extern "C" bool RPBowRemoteIsHoldB(void* pController);

extern "C" int RPBowLaneIsPathLeftOfPins(RPBowLane* pLane, const nw4r::math::VEC3* pPos,
                           const nw4r::math::VEC3* pDir, f32 offset);
extern "C" void RPBowRemoteSetAccParam(void* pController, f32 radius,
                                       f32 sensitivity);
extern "C" s32 RPBowRemoteGetReadLength(void* pController);
extern "C" nw4r::math::VEC3 RPBowRemoteGetAcc(void* pController, int index);
extern "C" bool RPBowAccAnalyzerIsSpiking(RPBowAccAnalyzer* pSwing);
extern "C" void* RPBowAccAnalyzerUpdate(RPBowAccAnalyzer* pSwing, nw4r::math::VEC3* pPoints,
                              int count, bool held, f32 scale, bool leftHanded);
extern "C" bool RPBowAccAnalyzerGetRumble(RPBowAccAnalyzer* pSwing, f32* pPower, int* pFrame);
extern "C" void RPBowRemoteStartRumble(void* pController, f32 power, int frame);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowAimHolder* pHolder);
extern "C" nw4r::math::VEC3 fn_8031FCB4(RPBowAimHolder* pHolder);
extern "C" f32 fn_80321F0C(const RPBowAimState* pState, f32 rad);
extern "C" f32 fn_80321FB0(void* pThis, f32 column, f32 row);

// Speed values of the Bowling Excel file
struct RPBowExcelSpeeds {
    u8 _00[0x1BB4];
    f32 values[]; // at 0x1BB4
};

// The number of speed values
extern const s32 lbl_804C5DCC;

// Keeps an angle within -pi to pi
static inline f32 WrapAngle(f32 angle) {
    while (angle > 6.28318f) {
        angle -= 6.28318f;
    }
    while (angle < -6.28318f) {
        angle += 6.28318f;
    }
    if (angle > 3.14159f) {
        angle = -3.14159f + (angle - 3.14159f);
    }
    if (angle < -3.14159f) {
        angle = 3.14159f - (-angle - 3.14159f);
    }
    return angle;
}

// Turns a direction about the vertical axis
static inline nw4r::math::VEC3 RotateDir(nw4r::math::VEC3 dir, f32 angle) {
    nw4r::math::MTX34 rot;
    nw4r::math::MTX34RotXYZRad(&rot, 0.0f, angle, 0.0f);
    nw4r::math::VEC3TransformNormal(&dir, &rot, &dir);
    return dir;
}

// The ball velocity kept by the lane
static inline nw4r::math::VEC3 GetBallVelocity(RPBowLane* pLane) {
    return *reinterpret_cast<nw4r::math::VEC3*>(
        &pLane->throwContext.spin);
}

// A table in the Bowling Excel file: one row of 16 values per entry
struct RPBowExcelTable {
    u8 _00[0x17B4];
    f32 rows[][16]; // at 0x17B4
};

// The number of rows in that table
extern const s32 lbl_804C5DC8;

extern "C" {

// Debug drawing helpers of RPUtlLytBase. The colors are packed RGBA words.
void fn_801C38B8(f32 x, f32 y, const char* pText, u32 color, BOOL shadow,
                 f32 scale);
void fn_801C39CC(f32 x, f32 y);
void fn_801C39E4();
void beginDrawLine__12RPUtlLytBaseFUliUc(u32 color, int num, u8 width);
void fn_801C3B94(u32 color, int width, f32 x0, f32 y0, f32 x1, f32 y1);
void fn_801C3CB0(u32 color, f32 x0, f32 y0, f32 x1, f32 y1);
void fn_801C3D40(u32 color, int width, f32 x0, f32 y0, f32 x1, f32 y1);

} // extern "C"

// The last swing areas shown by the debug view
static f32 lbl_804BF9B0[2];

// The launch angle for a swing angle (same as in fn_8032212C)
static inline f32 CalcLaunchAngle(const RPBowAimState* pState, f32 angle) {
    f32 result;
    if (angle > 1.570795f) {
        f32 t = 1.570795f + angle;
        f32 d = 3.14159f - t;
        result = pState->param.curveHigh * d + t;
    } else if (angle < -1.570795f) {
        result = pState->param.curveLow;
    } else {
        f32 d = 1.570795f - angle;
        result = -d * pState->param.curveScale + 3.14159f;
    }
    return result;
}

// Tells if the swing was started since the last call
static inline bool CheckStarted(RPBowAccAnalyzer* pSwing) {
    bool started = pSwing->track.isStarted;
    pSwing->track.isStarted = false;
    return started;
}

// Throws the ball. The original copies the velocity once more before the
// call, so it goes through a by-value argument (RPBowNPC has a similar helper)
static inline void ThrowBall(const RPBowAimState* pState,
                             nw4r::math::VEC3 velocity) {
    pState->pLane->ThrowBall(&velocity, pState->work.released);
}

static inline RPBowExcelTable* GetExcelTable() {
    return static_cast<RPBowExcelTable*>(
        RPBowResourceManager::sInstance->pGlobalFile);
}

// Reads one cell of the Excel table. The table must go through a local, or
// callers get other registers.
static inline f32 GetTableValue(int row, int column) {
    RPBowExcelTable* pTable = GetExcelTable();
    return pTable->rows[row][column];
}

// Reads column 7 of the Excel table at a row and a fraction to the next row
static inline f32 GetStraightRateAt(int idx, f32 frac) {
    if (idx < 0) {
        idx = 0;
    }

    if (idx >= lbl_804C5DC8 - 1) {
        int last = lbl_804C5DC8 - 1;
        return static_cast<RPBowExcelTable*>(RPBowResourceManager::sInstance->pGlobalFile)->rows[last][7];
    }
    return frac * (static_cast<RPBowExcelTable*>(RPBowResourceManager::sInstance->GetGlobalFile())->rows[idx + 1][7] - static_cast<RPBowExcelTable*>(RPBowResourceManager::sInstance->GetGlobalFile())->rows[idx][7]) + static_cast<RPBowExcelTable*>(RPBowResourceManager::sInstance->GetGlobalFile())->rows[idx][7];
}

// Reads column 7 of the Excel table at a fractional row
static inline f32 GetStraightRate(f32 x) {
    int idx = (int)x;
    f32 frac = x - idx;
    return GetStraightRateAt(idx, frac);
}

// Reads the speed table at a fractional index
static inline f32 GetSpeedValue(f32 x) {
    int idx = (int)x;
    f32 frac = x - idx;
    if (idx < 0) {
        idx = 0;
    }

    if (idx >= lbl_804C5DCC - 1) {
        int last = lbl_804C5DCC - 1;
        return static_cast<RPBowExcelSpeeds*>(
                   RPBowResourceManager::sInstance->pGlobalFile)
            ->values[last];
    }
    return frac * (static_cast<RPBowExcelSpeeds*>(
                       RPBowResourceManager::sInstance->GetGlobalFile())
                       ->values[idx + 1] -
                   static_cast<RPBowExcelSpeeds*>(
                       RPBowResourceManager::sInstance->GetGlobalFile())
                       ->values[idx]) +
           static_cast<RPBowExcelSpeeds*>(
                       RPBowResourceManager::sInstance->GetGlobalFile())
                       ->values[idx];
}

RPBowSequenceActor::~RPBowSequenceActor() {}

extern "C" {

/**
 * @brief Creates the sound actors and sets the default parameters
 */
void fn_80323228(RPBowAimState* pState) {
    RPBowAimParam& rParam = pState->param;
    std::memset(&rParam, 0, sizeof(rParam));

    pState->pSePlayer = new RPBowSequenceActor();
    pState->pSeObject =
        reinterpret_cast<RPBowAimSeObject*>(new RPBowSoundObject());

    rParam.curveLow = 2.28f;
    rParam.curveScale = 0.14f;
    rParam.curveHigh = 0.57f;
    rParam.field_0x450 = 2.0f;
    rParam.moveStep = 0.1f;
    rParam.turnStep = 0.0015f;
    rParam.fastMoveStep = 0.05f;
    rParam.fastTurnStep = 0.0006f;
    rParam.sensitivity = 0.1f;
    rParam.swingScale = 3.4f;
    rParam.moveLimit = 6.0f;
    rParam.turnLimit = 0.14f;
    rParam.field_0x474 = 0.3f;
    rParam.minSpeed = 1.2f;
    rParam.debugDraw = false;
    rParam.maxSpeedRatio = 0.01f;
    rParam.spinBase = nw4r::math::VEC3(-0.22f, 0.0f, -0.22f);
    rParam.spinAxis = nw4r::math::VEC3(-1.0f, 1.0f, 0.0f);
    rParam.field_0x49C = 0.22f;
    rParam.field_0x4A0 = 1.8f;
    rParam.field_0x4A4 = 1.8f;
    rParam.field_0x4A8 = 0.22f;
    rParam.areaFrames = 15;
    rParam.field_0x4B0 = 85.0f;
    rParam.sensitivity = 1.0f;
    rParam.swingScale = 3.4f;
    rParam.angleMaps.negative.inMin = -90.0f;
    rParam.angleMaps.negative.inMax = -20.0f;
    rParam.angleMaps.negative.outMin = 0.2f;
    rParam.angleMaps.negative.outMax = 1.0f;
    rParam.angleMaps.positive.inMin = 100.0f;
    rParam.angleMaps.positive.inMax = 180.0f;
    rParam.angleMaps.positive.outMin = 1.0f;
    rParam.angleMaps.positive.outMax = 0.1f;
    rParam.liftScale = 0.7f;
    rParam.holdFrames = 50;
    rParam.speedBlend = 0.8f;
    rParam.laneHalfWidth = 0.7f;
    rParam.aimOffset = 0.15f;

    pState->field_0x534 = 0.0f;
}

/**
 * @brief Sets up the throw state with its helpers
 */
void fn_803231A4(RPBowAimState* pState, void* pController,
                 RPBowAccAnalyzer* pSwing, RPBowLane* pLane,
                 RPBowAimHolder* pHolder, f32 center, bool leftHanded) {
    pState->pController = pController;
    pState->pSwing = pSwing;
    pState->pLane = pLane;
    pState->pHolder = pHolder;
    std::memset(&pState->work, 0, sizeof(pState->work));

    pState->work.leftHanded = leftHanded;
    RPBowAccAnalyzerResetThrow(pState->pSwing);
    pState->work.center = center;
    pState->work.position = center;
    pState->work.idleFrames = 1000;
    RPBowRemoteResetHoldB(pState->pController);
}

/**
 * @brief Moves or turns the bowler from the D-pad before the throw
 */
void fn_80322B68(RPBowAimState* pState, BOOL checkLane, f32 moveLimit,
                 f32 turnLimit) {
    pState->pSePlayer->mRemoteFlag =
        RPBowRemoteGetChannelFlag(pState->pController);
    pState->pSeObject->playerFlag =
        RPBowRemoteGetChannelFlag(pState->pController);

    if (moveLimit < 0.0f) {
        moveLimit = pState->param.moveLimit;
    }
    if (turnLimit < 0.0f) {
        turnLimit = pState->param.turnLimit;
    }

    if (pState->work.locked) {
        return;
    }

    if (RPBowRemoteIsTriggerAimMode(pState->pController)) {
        pState->work.turnMode = 1 - pState->work.turnMode;
        StartAimSe(
            0xB, RPBowRemoteGetChannelFlag(pState->pController));
        StartAimSe(
            0xC, RPBowRemoteGetChannelFlag(pState->pController));
    }

    BOOL canLeft = TRUE;
    BOOL canRight = TRUE;
    if (checkLane) {
        f32 c = -(f32)std::cos(pState->work.rotation);
        f32 sn = (f32)std::sin(pState->work.rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        f32 dist = 20.0f;
        f32 slope = dir.x / dir.z;
        f32 room = moveLimit - pState->param.laneHalfWidth;
        f32 x = -slope * dist + pState->work.position;
        if (x < -room) {
            canLeft = FALSE;
        }
        if (x > room) {
            canRight = FALSE;
        }
    }

    BOOL moved = FALSE;
    BOOL hitLimit = FALSE;
    if (pState->work.turnMode == 0) {
        f32 step = pState->work.fast ? pState->param.fastMoveStep : pState->param.moveStep;
        if (RPBowRemoteIsHoldLeft(pState->pController)) {
            if (canLeft) {
                moved = TRUE;
                pState->work.position -= step;
            } else {
                hitLimit = TRUE;
            }
        }
        if (RPBowRemoteIsHoldRight(pState->pController)) {
            if (canRight) {
                moved = TRUE;
                pState->work.position += step;
            } else {
                hitLimit = TRUE;
            }
        }
    } else {
        f32 step = pState->work.fast ? pState->param.fastTurnStep : pState->param.turnStep;
        if (RPBowRemoteIsHoldLeft(pState->pController)) {
            if (canLeft) {
                moved = TRUE;
                pState->work.rotation -= step;
            } else {
                hitLimit = TRUE;
            }
        }
        if (RPBowRemoteIsHoldRight(pState->pController) && canRight) {
            moved = TRUE;
            pState->work.rotation += step;
        }
    }

    if (pState->work.position < -moveLimit + pState->work.center) {
        pState->work.position = -moveLimit + pState->work.center;
        hitLimit = TRUE;
    }
    if (pState->work.position > moveLimit + pState->work.center) {
        pState->work.position = moveLimit + pState->work.center;
        hitLimit = TRUE;
    }
    if (pState->work.rotation < -turnLimit) {
        pState->work.rotation = -turnLimit;
        hitLimit = TRUE;
    }
    if (pState->work.rotation > turnLimit) {
        pState->work.rotation = turnLimit;
        hitLimit = TRUE;
    }

    u8 wasBlocked = pState->work.blocked;
    pState->work.blocked = FALSE;
    if (hitLimit) {
        if (!wasBlocked) {
            StartAimSe(
                0x29, RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(
                0x2A, RPBowRemoteGetChannelFlag(pState->pController));
        }
        pState->work.blocked = TRUE;
    } else if (moved) {
        if (pState->work.turnMode == 0) {
            pState->pSePlayer->holdSound(
                5UL, RPBowRemoteGetChannelFlag(pState->pController));
            pState->pSePlayer->holdSound(
                6UL, RPBowRemoteGetChannelFlag(pState->pController));
        } else {
            pState->pSePlayer->holdSound(
                7UL, RPBowRemoteGetChannelFlag(pState->pController));
            pState->pSePlayer->holdSound(
                8UL, RPBowRemoteGetChannelFlag(pState->pController));
        }
    }

    BOOL toggle = FALSE;
    if (pState->work.fast && (RPBowRemoteIsTriggerUp(pState->pController) ||
                         RPBowRemoteIsTriggerB(pState->pController))) {
        toggle = TRUE;
        if (RPBowRemoteIsTriggerB(pState->pController)) {
            pState->work.idleFrames = 0;
        }
    }
    if (!pState->work.fast && RPBowRemoteIsTriggerUp(pState->pController)) {
        toggle = TRUE;
    }

    if (toggle) {
        pState->work.fast = !pState->work.fast;
        pState->work.idleFrames = 0;
        if (pState->work.fast) {
            StartAimSe(
                0xD, RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(
                0xE, RPBowRemoteGetChannelFlag(pState->pController));
        } else {
            StartAimSe(
                0xF, RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(
                0x10, RPBowRemoteGetChannelFlag(pState->pController));
        }
    }

    if (pState->work.fast) {
        pState->work.idleFrames = 0;
    } else {
        pState->work.idleFrames++;
    }
}

/**
 * @brief Tracks the swing and launches the ball when it is released
 */
void fn_8032212C(RPBowAimState* pState) {
    f32 c;
    f32 speed;
    f32 spin;

    if (!pState->work.locked) {
        c = -(f32)std::cos(pState->work.rotation);
        f32 sn = (f32)std::sin(pState->work.rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        nw4r::math::VEC3 pos(pState->work.position, 0.0f, pState->work.aimDepth);
        pState->work.hitSide = RPBowLaneIsPathLeftOfPins(
            pState->pLane, &pos, &dir,
            pState->work.leftHanded ? -pState->param.aimOffset
                                    : pState->param.aimOffset);
    }

    RPBowRemoteSetAccParam(pState->pController, 0.0f,
                           pState->param.sensitivity);
    int count = RPBowRemoteGetReadLength(pState->pController);
    if (count > 16) {
        count = 16;
    }

    nw4r::math::VEC3 points[16];
    for (int i = 0; i < count; i++) {
        points[i] = RPBowRemoteGetAcc(pState->pController, count - i - 1);
    }

    RPBowAccAnalyzerIsSpiking(pState->pSwing);
    bool held = false;
    if (RPBowRemoteIsHoldB(pState->pController) &&
        pState->work.idleFrames > pState->param.holdFrames) {
        held = true;
    }
    RPBowAccAnalyzerUpdate(pState->pSwing, points, count, held,
                pState->param.swingScale, pState->work.leftHanded);

    f32 power;
    int frame;
    if (RPBowAccAnalyzerGetRumble(pState->pSwing, &power, &frame)) {
        RPBowRemoteStartRumble(pState->pController, power, frame);
    }

    if (CheckStarted(pState->pSwing)) {
        // The holder is the lane NPC (RPBowPlayer); see RPBowAimHolder
        reinterpret_cast<RPBowPlayer*>(pState->pHolder)->startThrow();
        pState->work.locked = 1;
        StartAimSe(9, RPBowRemoteGetChannelFlag(pState->pController));
        StartAimSe(10, RPBowRemoteGetChannelFlag(pState->pController));
    }

    RPBowAimHolder* pHolder = pState->pHolder;
    pHolder->SetSwing(pState->pSwing->track.shownAngle,
                      pState->pSwing->track.phase <= 2,
                      pState->pSwing->track.isReleased);

    if (pState->pSwing->track.phase >= RPBowSwingTrack::EPhase_Forward &&
        pState->pSwing->track.angle > -1.2217295f &&
        pState->pSwing->track.angle < 3.0543237f) {
        pState->work.curve = 1;
    }

    if (!pState->work.thrown) {
        nw4r::math::MTX34 mtx;
        fn_8031EFE4(&mtx, pState->pHolder);
        pState->pLane->throwContext.ballMtx = mtx;

        if (pState->pSwing->track.isReleased) {
            if (pState->pSwing->track.speed > pState->param.minSpeed) {
                f32 angle;
                if (pState->work.curve) {
                    angle = WrapAngle(pState->pSwing->track.releaseAngle);
                } else {
                    angle = 3.0543237f;
                }

                f32 launch = CalcLaunchAngle(pState, angle);
                f32 lc = (f32)std::cos(launch);
                f32 ls = (f32)std::sin(launch);
                nw4r::math::VEC3 vel(0.0f, ls, lc);
                if (pState->pSwing->track.isEarlyRelease) {
                    pState->work.released = 1;
                    vel = -vel;
                }

                vel *= GetSpeedValue(pState->pSwing->track.speed);

                nw4r::math::VEC3 out(vel.x, vel.y * pState->param.liftScale,
                                     vel.z);
                nw4r::math::MTX34 rot;
                nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pState->work.rotation,
                                           0.0f);
                nw4r::math::VEC3TransformNormal(&out, &rot, &out);
                ThrowBall(pState, out);
            } else {
                pState->work.released = 1;
                ThrowBall(pState, nw4r::math::VEC3(0.0f, -0.0001f, 0.0f));
            }

            pState->pSeObject->StopSe(3, 0);
            pState->pSeObject->StopSe(4, 0);
            pState->work.thrown = 1;
        }
    }

    if (!pState->work.spinSet && pState->pSwing->track.isPowerReady) {
        speed = pState->pSwing->track.speed;
        spin = 10.0f * pState->pSwing->track.twist;
        f32 curve = fn_80321F0C(pState, WrapAngle(pState->pSwing->track.releaseAngle));
        f32 amount = fn_80321FB0(pState, speed, spin);
        amount *= curve;
        nw4r::math::VEC3 spinVec = pState->param.spinBase * amount;
        nw4r::math::VEC3 axis = pState->param.spinAxis;
        if (!pState->work.leftHanded) {
            axis.x *= -1.0f;
            spinVec.x *= -1.0f;
        }
        if ((pState->work.leftHanded && pState->work.hitSide) ||
            (!pState->work.leftHanded && !pState->work.hitSide)) {
            axis.x *= -1.0f;
            spinVec.x *= -1.0f;
        }

        nw4r::math::MTX34 rot;
        nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pState->work.rotation, 0.0f);
        nw4r::math::VEC3TransformNormal(&spinVec, &rot, &spinVec);
        nw4r::math::VEC3TransformNormal(&axis, &rot, &axis);
        pState->pLane->QueueBallPush(&axis, &spinVec);
        pState->work.spinSet = 1;
    }

    if (pState->pSwing->track.isSideReady && !pState->work.speedSet) {
        if (pState->pSwing->track.side == RPBowSwingTrack::ESide_Turned) {
            nw4r::math::VEC3 vel = GetBallVelocity(pState->pLane);
            f32 len = nw4r::math::VEC3Len(&vel);
            if (len / pState->pSwing->track.speed > pState->param.maxSpeedRatio) {
                nw4r::math::VEC3Normalize(&vel, &vel);
                f32 speed = pState->pSwing->track.speed;
                f32 scale = pState->param.speedBlend *
                                (pState->param.maxSpeedRatio * speed - len) +
                            len;
                vel *= scale;

                f32 blend = GetStraightRate(10.0f * pState->pSwing->track.twist);
                vel = GetBallVelocity(pState->pLane) +
                      (vel - GetBallVelocity(pState->pLane)) * blend;
                pState->pLane->QueueBallSpin(&vel);
            }
        }
        pState->work.speedSet = 1;
    }

    pState->pSeObject->SetPosition(fn_8031FCB4(pState->pHolder) +
                                   nw4r::math::VEC3(0.0f, 4.0f, 0.0f));
}

/**
 * @brief Tells if the speed of the swing is ready to be judged
 */
bool fn_80322114(RPBowAimState* pState) {
    return pState->pSwing->track.readyLevel == 2;
}

/**
 * @brief Reads the Excel table at a fractional column and a fractional row,
 * interpolating linearly in both
 */
f32 fn_80321FB0(void* /* pThis */, f32 column, f32 row) {
    f32 values[32];

    f32 col = column - 1.0f;
    int colIdx = (int)col;
    if (colIdx >= 14) {
        colIdx = 14;
    }

    f32 colFrac = col - colIdx;
    if (colIdx < 0) {
        colIdx = 0;
        colFrac = 0.0f;
    }

    for (int i = 0; i < lbl_804C5DC8; i++) {
        int idx0 = colIdx;
        int idx1 = colIdx + 1;
        if (idx0 >= 6) {
            idx0 = 6;
        }
        if (idx1 >= 6) {
            idx1 = 6;
        }

        f32 v0 = GetTableValue(i, idx0);
        f32 v1 = GetTableValue(i, idx1);
        if (v0 < 0.0f) {
            v0 = 0.0f;
        }
        if (v1 < 0.0f) {
            v1 = 0.0f;
        }

        values[i] = colFrac * (v1 - v0) + v0;
    }

    int rowIdx = (int)row;
    f32 rowFrac = row - rowIdx;
    if (rowIdx < 0) {
        rowIdx = 0;
    }

    int last = lbl_804C5DC8 - 1;
    if (rowIdx >= last) {
        return values[last];
    }

    return rowFrac * (values[rowIdx + 1] - values[rowIdx]) + values[rowIdx];
}

#pragma push
#pragma dont_inline on
/**
 * @brief Maps an angle through the range for its sign
 */
f32 fn_80321F0C(const RPBowAimState* pState, f32 rad) {
    f32 deg = 180.0f * rad / 3.14159f;

    if (deg < 0.0f) {
        f32 t = (deg - pState->param.angleMaps.negative.inMin) /
                (pState->param.angleMaps.negative.inMax - pState->param.angleMaps.negative.inMin);
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        return t * (pState->param.angleMaps.negative.outMax - pState->param.angleMaps.negative.outMin) +
               pState->param.angleMaps.negative.outMin;
    }

    f32 t = (deg - pState->param.angleMaps.positive.inMin) /
            (pState->param.angleMaps.positive.inMax - pState->param.angleMaps.positive.inMin);
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return t * (pState->param.angleMaps.positive.outMax - pState->param.angleMaps.positive.outMin) +
           pState->param.angleMaps.positive.outMin;
}
#pragma pop

/**
 * @brief Draws the debug view of the throw: the swing dial, the curve table
 * and the speed table
 *
 * The float registers match since the launch angle of the first loop is no
 * named local: both angles are computed inside the call, the sine through
 * sinf, and CalcLaunchAngle keeps its steps in named locals. A named local
 * for the angle is coloured before the constants of the later loops and
 * shifts all of them by one register (f19 to f28).
 * The turned-swing block matches since the second rate splits its row in
 * locals of this function and calls GetStraightRateAt (REVIEW: a guess, the
 * first rate may be the one, or both; any of them gives the same code).
 * "lbl_804C5DC8 - 1" of the two rates is one value that lives over two
 * calls. It has exactly one neighbour too many for the allocator's first
 * sweep, so it was put off and took r31, not r28. One integer value less in
 * its range (a constant color that needs one instruction, as a test) or the
 * index of one rate as a local of this function gives r28. Forms of the
 * inline alone never did.
 * The swing pointer of the last section (the test of isReleased down to the
 * two areas) is in r5, with r4 free. A trace of the register allocator
 * shows why no form of the pointer alone gave that: with r3 taken by the
 * frame, r4 is the lowest free register, and no other value is live there.
 * It is in r5 because it is the third integer argument of the sprintf that
 * follows: the text of the two areas gets the swing as an argument that the
 * format does not use (REVIEW: a guess at a leftover of the debug text; the
 * code needs the pointer in a local that is passed to that sprintf, its
 * place among the arguments and the place of the local do not change it).
 */
void fn_80320EFC(RPBowAimState* pState) {
    char buf3[256];
    char buf2[256];
    char buf1[256];
    char buf0[256];

    if (!pState->param.debugDraw) {
        return;
    }

    // Swing dial
    {
        f32 left = 50.0f;
        f32 right = 180.0f;
        f32 top = 300.0f;
        f32 bottom = 430.0f;
        f32 cx = 0.5f * (left + right);
        f32 cy = 0.5f * (top + bottom);

        fn_801C3B94(0x60FFFFFF, 8, left, cy, right, cy);
        fn_801C3B94(0x60FFFFFF, 8, cx, top, cx, bottom);
        fn_801C3D40(0x60FFFFFF, 8, left, top, right, bottom);
        f32 s = (f32)std::sin(pState->pSwing->track.angle);
        f32 c = (f32)std::cos(pState->pSwing->track.angle);
        fn_801C3B94(0xFFFFFF00, 24, cx, cy, 60.0f * c + cx, 60.0f * s + cy);

        for (int i = 0; i < 32; i++) {
            f32 a = 2.0f * (3.14159f * (i / 32.0f)) - 3.14159f;
            f32 px = 60.0f * (f32)std::cos(a) + cx;
            f32 py = 60.0f * (f32)std::sin(a) + cy;
            fn_801C3CB0(0xC0FF0000, cx - 2.0f, cy - 2.0f, 2.0f + cx,
                        2.0f + cy);
            fn_801C3B94(0xC0FFFFFF, 8, px, py,
                        px - 15.0f * (f32)std::cos(CalcLaunchAngle(pState, a)),
                        py - 15.0f * sinf(CalcLaunchAngle(pState, a)));
        }

        f32 a;
        a = 0.0f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        fn_801C38B8(80.0f * c + cx, 80.0f * s + cy, "0", 0xFFFFFFFF, 1, 1.0f);
        a = 1.570795f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        fn_801C38B8(80.0f * c + cx, 80.0f * s + cy - 5.0f, "90", 0xFFFFFFFF, 1,
                    1.0f);
        a = -1.570795f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        fn_801C38B8(80.0f * c + cx, 80.0f * s + cy, "-90", 0xFFFFFFFF, 1, 1.0f);
        a = -2.9670572f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        fn_801C38B8(80.0f * c + cx, 80.0f * s + cy - 3.0f, "-180", 0xFFFFFFFF,
                    1, 1.0f);
        a = 3.14159f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        fn_801C38B8(80.0f * c + cx, 80.0f * s + cy, "180", 0xFFFFFFFF, 1, 1.0f);

        for (int i = 0; i < 64; i++) {
            f32 a = 2.0f * (3.14159f * (i / 64.0f)) - 3.14159f;
            f32 px = 50.0f * (f32)std::cos(a) + cx;
            f32 py = 50.0f * (f32)std::sin(a) + cy;
            u8 c = 255.0f *
                   fn_80321F0C(pState, a);
            fn_801C3CB0(0xFF000000 | c << 16 | c << 8 | c, px - 3.0f,
                        py - 3.0f, 3.0f + px, 3.0f + py);
        }

        if (pState->pSwing->track.isReleased) {
            c = (f32)std::cos(WrapAngle(pState->pSwing->track.releaseAngle));
            s = (f32)std::sin(WrapAngle(pState->pSwing->track.releaseAngle));
            fn_801C3B94(0xFFA00000, 16, cx, cy, 80.0f * c + cx,
                        80.0f * s + cy);
            s = (f32)std::sin(pState->pSwing->track.topAngle);
            c = (f32)std::cos(pState->pSwing->track.topAngle);
            fn_801C3B94(0xFFFF00FF, 16, cx, cy, 80.0f * c + cx,
                        80.0f * s + cy);
        }
    }

    // Curve table
    {
        f32 x0 = 570.0f;
        f32 y0 = 350.0f;
        f32 w = 200.0f;
        f32 h = 330.0f;
        f32 sx = 12.0f;
        f32 sy = 28.0f;

        fn_801C3CB0(0xA0000000, x0 - 80.0f, y0 - h - 50.0f, x0 + w + 50.0f,
                    y0 + 300.0f);
        fn_801C3B94(0xFFFFFFFF, 16, x0, y0, x0 + w, y0);
        fn_801C3B94(0xFFFFFFFF, 16, x0, y0, x0, y0 - h);

        for (f32 col = 1.0f; col <= 16.0f; col += 1.0f) {
            f32 x;
            f32 y;
            beginDrawLine__12RPUtlLytBaseFUliUc(0xFF808000, 16, 8);
            for (int i = 0; i < 16; i++) {
                f32 t = 16.0f * (i / 16.0f);
                y = y0 - sy * fn_80321FB0(pState, col, t);
                x = sx * t + x0;
                fn_801C39CC(x, y);
            }
            fn_801C39E4();
            std::sprintf(buf2, "P=%3.2f", col);
            fn_801C38B8(x, y, buf2, 0xFFFF00FF, 0, 0.7f);
        }

        beginDrawLine__12RPUtlLytBaseFUliUc(0xFF80FF80, 16, 8);
        for (int i = 0; i < 16; i++) {
            f32 t = 16.0f * (i / 16.0f);
            fn_801C39CC(sx * t + x0,
                        y0 - sy * (10.0f * GetStraightRate(t)));
        }
        fn_801C39E4();

        if (pState->pSwing->track.isPowerReady) {
            f32 x = sx * (10.0f * pState->pSwing->track.twist) + x0;
            fn_801C3B94(0xFFFF00FF, 8, x, 30.0f + y0, x, y0 - h);
            std::sprintf(buf3, "%3.2f", 10.0f * pState->pSwing->track.twist);
            fn_801C38B8(sx * (10.0f * pState->pSwing->track.twist) + x0,
                        36.0f + y0, buf3, 0xFFFF00FF, 1, 1.0f);

            beginDrawLine__12RPUtlLytBaseFUliUc(0xFFFFFF00, 16, 8);
            for (int i = 0; i < 16; i++) {
                f32 t = 16.0f * (i / 16.0f);
                f32 v = fn_80321FB0(pState, pState->pSwing->track.speed, t);
                fn_801C39CC(sx * t + x0, y0 - sy * v);
            }
            fn_801C39E4();

            f32 v = fn_80321FB0(pState, pState->pSwing->track.speed,
                                10.0f * pState->pSwing->track.twist);
            fn_801C3B94(0xFFFF00FF, 8, x0 - 20.0f, y0 - sy * v, x0 + w,
                        y0 - sy * v);
            std::sprintf(buf3, "%3.2f", v);
            fn_801C38B8(x0 - 42.0f, y0 - sy * v, buf3, 0xFFFF00FF, 1, 1.0f);
            std::sprintf(buf3, "\x83\x70\x83\x8F\x81\x5B:%3.2f",
                         pState->pSwing->track.speed);
            fn_801C38B8(0.8f * w + x0, y0 - 30.0f, buf3, 0xFFFF00FF, 1, 1.0f);
        }

        if (pState->pSwing->track.isSideReady &&
            pState->pSwing->track.side == RPBowSwingTrack::ESide_Turned) {
            std::sprintf(
                buf3,
                "\x83\x58\x83\x67\x83\x8C\x81\x5B\x83\x67\x90\xAC\x97\xA7:%5.2f",
                GetStraightRate(10.0f * pState->pSwing->track.twist));
            fn_801C38B8(w / 2.0f + x0, y0 - h / 2.0f - 80.0f, buf3, 0xFF40FF40,
                        1, 1.0f);
            // The row, its index and the fraction are locals of this function
            // here: with the index inside GetStraightRate, the last row of the
            // two rates is coloured first and takes r31 instead of r28.
            f32 row = 10.0f * pState->pSwing->track.twist;
            int idx = (int)row;
            f32 frac = row - idx;
            f32 y = y0 - sy * (10.0f * GetStraightRateAt(idx, frac));
            fn_801C3B94(0xFF40FF40, 8, x0 - 20.0f, y, x0 + w, y);
        }
    }

    // Speed table
    {
        f32 x0 = 80.0f;
        f32 y0 = 200.0f;
        f32 w = 200.0f;
        f32 h = 180.0f;
        f32 sx = 12.0f;
        f32 sy = 17.0f;

        fn_801C3CB0(0xA0000000, x0 - 80.0f, y0 - h - 50.0f, x0 + w + 50.0f,
                    y0 + 45.0f);
        fn_801C3B94(0xFFFFFFFF, 16, x0, y0, x0 + w, y0);
        fn_801C3B94(0xFFFFFFFF, 16, x0, y0, x0, y0 - h);

        beginDrawLine__12RPUtlLytBaseFUliUc(0xFFFFFF00, 32, 8);
        for (int i = 0; i < 32; i++) {
            f32 t = 16.0f * (i / 32.0f);
            fn_801C39CC(sx * t + x0, y0 - sy * GetSpeedValue(t));
        }
        fn_801C39E4();

        if (pState->pSwing->track.isReleased) {
            f32 x = sx * pState->pSwing->track.speed + x0;
            fn_801C3B94(0xFFFF00FF, 8, x, 30.0f + y0, x, y0 - h);
            f32 speed = pState->pSwing->track.speed;
            std::sprintf(buf1, "%3.2f", speed);
            fn_801C38B8(sx * pState->pSwing->track.speed + x0, 36.0f + y0, buf1,
                        0xFFFF00FF, 1, 1.0f);

            f32 v = GetSpeedValue(pState->pSwing->track.speed);
            fn_801C3B94(0xFFFF00FF, 8, x0 - 20.0f, y0 - sy * v, x0 + w,
                        y0 - sy * v);
            std::sprintf(buf1, "%3.2f", v);
            fn_801C38B8(x0 - 42.0f, y0 - sy * v, buf1, 0xFFFF00FF, 1, 1.0f);
        }
    }

    // Swing areas and the judgement
    RPBowAccAnalyzer* pSwing = pState->pSwing;
    if (pSwing->track.isReleased) {
        if (pSwing->track.releaseFrame < pState->param.areaFrames) {
            f32 a1 = pSwing->track.areaNegative;
            f32 a2 = pSwing->track.areaPositive;
            lbl_804BF9B0[0] = a1;
            lbl_804BF9B0[1] = a2;
        }

        // The swing is an argument the format does not use (see above)
        std::sprintf(buf0,
                     "\x96\xCA\x90\xCF\x31:%3.2f  \x96\xCA\x90\xCF\x32:%3.2f",
                     lbl_804BF9B0[0], lbl_804BF9B0[1], pSwing);
        fn_801C38B8(570.0f, 400.0f, buf0, 0xFFFFFFFF, 0, 1.0f);
        f32 b = pState->pSwing->track.maxPositiveX;
        f32 a = pState->pSwing->track.maxNegativeX;
        std::sprintf(buf0, "-:%3.2f%%", a / (a + b));
        fn_801C38B8(570.0f, 420.0f, buf0, 0xFFFFFFFF, 0, 1.0f);

        if (pState->work.judge == 1) {
            fn_801C38B8(570.0f, 440.0f, "\x90\xE2\x91\xCE\x81\x40\x89\x45",
                        0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 2) {
            fn_801C38B8(570.0f, 440.0f, "\x90\xE2\x91\xCE\x81\x40\x8D\xB6",
                        0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 3) {
            fn_801C38B8(570.0f, 440.0f, "\x89\x89\x8F\x6F\x81\x40\x89\x45",
                        0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 4) {
            fn_801C38B8(570.0f, 440.0f, "\x89\x89\x8F\x6F\x81\x40\x8D\xB6",
                        0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 5) {
            fn_801C38B8(570.0f, 440.0f,
                        "\x82\x77\x83\x8C\x81\x5B\x83\x67\x82\xC5\x83\x41"
                        "\x83\x45\x83\x67",
                        0xFFFFFFFF, 0, 1.0f);
        }
    }
}

void fn_80320EF8(RPBowAimState* /* pState */) {}

} // extern "C"

// These are read from memory, so the values come after the functions
extern const s32 lbl_804C5DC8 = 16;
extern const s32 lbl_804C5DCC = 16;
