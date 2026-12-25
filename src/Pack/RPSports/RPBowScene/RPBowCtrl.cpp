#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceActor.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>

#include <cstdio>
#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
//
// The unit lets the player aim with the D-pad, feeds the remote's samples to
// the swing analyzer, and throws the ball when the swing releases it.
//
// Positions: z = 0 is the foul line, the pins are at negative z, +x is right.
// One unit is 10 cm.
//
// MATCH: deferred inlining, so the functions are in reverse address order.

/**
 * @brief Maps an input range onto an output range
 */
struct RPBowRangeMap {
    f32 inMin;  // at 0x0
    f32 inMax;  // at 0x4
    f32 outMin; // at 0x8
    f32 outMax; // at 0xC
};

/**
 * @brief Spin rate for the angle of the arm at the release, in degrees
 */
struct RPBowAngleMaps {
    RPBowRangeMap negative; // at 0x0, arm above the horizontal in front
    RPBowRangeMap positive; // at 0x10, arm below it or behind
};

extern "C" void RPBowAccAnalyzerResetThrow(RPBowAccAnalyzer* pSwing);
extern "C" void RPBowRemoteResetHoldB(void* pController);

/**
 * @brief The RPBowSoundObject of the aim state, with the functions used here
 * @details Its vtable pointer is at 0x78, after the data of its first base.
 */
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
    // startSound with an unsigned int ID
    virtual void StartSe(u32 id, int actor) = 0; // at 0x60

    u8 _7C[0x4];
    u32 playerFlag; // at 0x80, remotes for the sounds
};

/**
 * @brief The RPBowPlayer of the aim state, with the members set here
 */
struct RPBowAimHolder {
    u8 _00[0x38];
    f32 armAngle;     // at 0x38, in radians
    bool isBackswing; // at 0x3C, the arm does not swing forward yet
    bool isReleased;  // at 0x3D

    void SetSwing(f32 newArmAngle, bool newIsBackswing, bool newIsReleased) {
        armAngle = newArmAngle;
        isBackswing = newIsBackswing;
        isReleased = newIsReleased;
    }
};

/**
 * @brief The tuning values of the throw
 * @details RPBowCtrlInit sets them once. The offsets are those in the aim
 * state. This unit does not read the members with a field_ name.
 */
struct RPBowAimParam {
    // Launch angle of the ball, see CalcLaunchAngle
    f32 launchFrontScale; // at 0x4
    f32 launchOverAngle;  // at 0x8, in radians, arm past straight up
    f32 launchBackScale;  // at 0xC

    u8 _10[0x440];
    f32 field_0x450; // at 0x450

    // Aiming with the D-pad, per frame. Turns are in radians
    f32 moveStep;     // at 0x454
    f32 turnStep;     // at 0x458
    f32 zoomMoveStep; // at 0x45C
    f32 zoomTurnStep; // at 0x460

    f32 sensitivity; // at 0x464, for RPBowRemoteSetAccParam
    f32 maxAcc;      // at 0x468, in G, largest that counts on each axis
    f32 moveLimit;   // at 0x46C, default distance from the center
    f32 turnLimit;   // at 0x470, default, in radians
    f32 field_0x474; // at 0x474
    f32 minSpeed;    // at 0x478, in G. A slower swing drops the ball

    //! Spin for each G of speed that a straight throw may keep
    f32 straightSpinRatio; // at 0x47C

    // The push that gives the ball its spin
    nw4r::math::VEC3 spinOffset; // at 0x480, from the center, in ball radii
    nw4r::math::VEC3 spinPush;   // at 0x48C

    bool debugDraw;           // at 0x498
    f32 field_0x49C;          // at 0x49C
    f32 field_0x4A0;          // at 0x4A0
    f32 field_0x4A4;          // at 0x4A4
    f32 field_0x4A8;          // at 0x4A8
    int areaFrames;           // at 0x4AC, frames of the areas (debug view)
    f32 field_0x4B0;          // at 0x4B0
    RPBowAngleMaps angleMaps; // at 0x4B4
    f32 liftScale;            // at 0x4D4, for the vertical velocity
    int zoomOutDelay;         // at 0x4D8, frames after the zoom without a swing
    f32 straightSpinBlend;    // at 0x4DC, how much of the extra spin is lost
    f32 edgeMargin;           // at 0x4E0, see checkLane in RPBowCtrlUpdateAim
    f32 pinSideMargin;        // at 0x4E4, for passesLeftOfPin
};

/**
 * @brief The part of the aim state that is cleared before every throw
 */
struct RPBowAimWork {
    f32 startZ;          // at 0x4E8, Z of the player, set by the sequences
    f32 rotation;        // at 0x4EC, in radians, positive to the right
    f32 position;        // at 0x4F0, X of the player
    int turnMode;        // at 0x4F4, the D-pad turns (1) or moves (0)
    u8 isSwingStarted;   // at 0x4F8, B was pressed, no more aiming
    u8 isThrown;         // at 0x4F9
    u8 isMisthrown;      // at 0x4FA, thrown backward or dropped
    u8 isSpinSet;        // at 0x4FB
    u8 _4FC;
    u8 isStraightSet;    // at 0x4FD, the test for a straight throw is done
    bool isRightHanded;  // at 0x4FE
    u8 _4FF;
    f32 center;          // at 0x500, X of the middle of the lane
    int judge;           // at 0x504, only the debug view reads it, never set
    int passesLeftOfPin; // at 0x508, the ball's path is left of the front pin
    bool isZoomed;       // at 0x50C, aims with a closer view of the pins
    u8 _50D[0x3];
    int zoomOutFrame;    // at 0x510, frames since the zoomed aim ended
    u8 isAtLimit;        // at 0x514, the last move went past a limit
    u8 isAngleValid;     // at 0x515, the arm came forward in a usable range
    u8 _516[0x2];
};

/**
 * @brief The aim and the throw of the current player
 * @details RPBowScene owns the only one, as RPBowAim. The sequences see it as
 * RPBowSequenceAim and update it while a player aims and throws.
 */
struct RPBowAimState {
    u8 _00[0x4];
    RPBowAimParam param;           // at 0x4
    RPBowAimWork work;             // at 0x4E8
    RPBowAccAnalyzer* pSwing;      // at 0x518
    RPBowLane* pLane;              // at 0x51C
    RPBowAimHolder* pHolder;       // at 0x520
    void* pController;             // at 0x524
    u8 _528[0x4];
    RPBowSequenceActor* pSePlayer; // at 0x52C
    RPBowAimSeObject* pSeObject;   // at 0x530
    f32 field_0x534;               // at 0x534, not read
};

extern "C" u32 RPBowRemoteGetChannelFlag(void* pController);

// Plays a system sound through the remote speakers.
// MATCH: the "unsigned int" startSound with the private system handle
// (mHandleSystemSe), so the handle is reached by its offset.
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

extern "C" int RPBowLaneIsPathLeftOfPins(RPBowLane* pLane,
                                         const nw4r::math::VEC3* pPos,
                                         const nw4r::math::VEC3* pDir,
                                         f32 offset);
extern "C" void RPBowRemoteSetAccParam(void* pController, f32 radius,
                                       f32 sensitivity);
extern "C" s32 RPBowRemoteGetReadLength(void* pController);
extern "C" nw4r::math::VEC3 RPBowRemoteGetAcc(void* pController, int index);
extern "C" bool RPBowAccAnalyzerIsSpiking(RPBowAccAnalyzer* pSwing);
extern "C" void* RPBowAccAnalyzerUpdate(RPBowAccAnalyzer* pSwing,
                                        nw4r::math::VEC3* pPoints, int count,
                                        bool held, f32 scale,
                                        bool isRightHanded);
extern "C" bool RPBowAccAnalyzerGetRumble(RPBowAccAnalyzer* pSwing,
                                          f32* pPower, int* pFrame);
extern "C" void RPBowRemoteStartRumble(void* pController, f32 power, int frame);

// Gets the matrix of the ball in the player's hand
extern "C" void RPBowPlayerGetBallMtx(nw4r::math::MTX34* pOutMtx,
                                      RPBowAimHolder* pHolder);
// Gets the position of the player
extern "C" nw4r::math::VEC3 RPBowPlayerGetWalkPos(RPBowAimHolder* pHolder);
extern "C" f32 RPBowCtrlGetAngleRate(const RPBowAimState* pState, f32 rad);
extern "C" f32 RPBowCtrlGetSpin(void* pThis, f32 column, f32 row);

/**
 * @brief The Bowling Excel file: ball speed for a swing of 0, 1, 2... G
 */
struct RPBowExcelSpeeds {
    u8 _00[0x1BB4];
    f32 values[]; // at 0x1BB4, SPEED_VALUE_NUM
};

extern const s32 SPEED_VALUE_NUM;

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

// The spin of the ball (angular velocity) kept by the lane
static inline nw4r::math::VEC3 GetBallSpin(RPBowLane* pLane) {
    return *reinterpret_cast<nw4r::math::VEC3*>(&pLane->throwContext.spin);
}

/**
 * @brief The Bowling Excel file: the spin table
 * @details One row for each 0.1 of twist. Columns 0 to 6 are the spin for a
 * swing of 1 to 7 G. Column 7 is the straight rate: how much a straight throw
 * loses of its extra spin. The other columns are not read.
 */
struct RPBowExcelTable {
    u8 _00[0x17B4];
    f32 rows[][16]; // at 0x17B4, SPIN_ROW_NUM
};

extern const s32 SPIN_ROW_NUM;

extern "C" {

// Debug drawing helpers of RPUtlDraw. The colors are packed ARGB words.
// Text
void RPUtlDrawText(f32 x, f32 y, const char* pText, u32 color, BOOL centerH,
                   f32 scale);
// Line strip: begin, one point, end
void beginDrawLine__12RPUtlLytBaseFUliUc(u32 color, int num, u8 width);
void RPUtlDrawVertex2D(f32 x, f32 y);
void RPUtlDrawEndLine();
// One line, a filled box and the outline of a box
void RPUtlDrawLine(u32 color, int width, f32 x0, f32 y0, f32 x1, f32 y1);
void RPUtlDrawFillRect(u32 color, f32 x0, f32 y0, f32 x1, f32 y1);
void RPUtlDrawRect(u32 color, int width, f32 x0, f32 y0, f32 x1, f32 y1);

} // extern "C"

// The swing areas that the debug view shows (areaNegative, areaPositive)
static f32 sLastAreas[2];

// Gets the direction in which the ball leaves the hand, as an angle in the
// plane of the swing: pi is flat toward the pins, less is up, more is down.
// The angle of the arm is 0 in front, pi/2 straight down and pi behind. With
// the arm straight down the ball leaves flat. An arm further in front throws
// it up a little, an arm behind throws it down.
static inline f32 CalcLaunchAngle(const RPBowAimState* pState, f32 angle) {
    f32 result;
    if (angle > 1.570795f) {
        f32 t = 1.570795f + angle;
        f32 d = 3.14159f - t;
        result = pState->param.launchBackScale * d + t;
    } else if (angle < -1.570795f) {
        result = pState->param.launchOverAngle;
    } else {
        f32 d = 1.570795f - angle;
        result = -d * pState->param.launchFrontScale + 3.14159f;
    }
    return result;
}

// Tells if the swing was started since the last call
static inline bool CheckStarted(RPBowAccAnalyzer* pSwing) {
    bool started = pSwing->track.isStarted;
    pSwing->track.isStarted = false;
    return started;
}

// MATCH: the velocity is passed by value, for one more copy
static inline void ThrowBall(const RPBowAimState* pState,
                             nw4r::math::VEC3 velocity) {
    pState->pLane->ThrowBall(&velocity, pState->work.isMisthrown);
}

static inline RPBowExcelTable* GetExcelTable() {
    return static_cast<RPBowExcelTable*>(
        RPBowResourceManager::sInstance->pGlobalFile);
}

// Reads one cell of the spin table.
// MATCH: the table goes through a local.
static inline f32 GetTableValue(int row, int column) {
    RPBowExcelTable* pTable = GetExcelTable();
    return pTable->rows[row][column];
}

// Reads the straight rate at a row and a fraction to the next row
static inline f32 GetStraightRateAt(int idx, f32 frac) {
    if (idx < 0) {
        idx = 0;
    }

    if (idx >= SPIN_ROW_NUM - 1) {
        int last = SPIN_ROW_NUM - 1;
        return static_cast<RPBowExcelTable*>(
                   RPBowResourceManager::sInstance->pGlobalFile)
            ->rows[last][7];
    }
    return frac * (static_cast<RPBowExcelTable*>(
                       RPBowResourceManager::sInstance->GetGlobalFile())
                       ->rows[idx + 1][7] -
                   static_cast<RPBowExcelTable*>(
                       RPBowResourceManager::sInstance->GetGlobalFile())
                       ->rows[idx][7]) +
           static_cast<RPBowExcelTable*>(
               RPBowResourceManager::sInstance->GetGlobalFile())
               ->rows[idx][7];
}

// Reads the straight rate at a fractional row (10 * twist)
static inline f32 GetStraightRate(f32 x) {
    int idx = (int)x;
    f32 frac = x - idx;
    return GetStraightRateAt(idx, frac);
}

// Reads the speed of the ball for a swing of x G
static inline f32 GetSpeedValue(f32 x) {
    int idx = (int)x;
    f32 frac = x - idx;
    if (idx < 0) {
        idx = 0;
    }

    if (idx >= SPEED_VALUE_NUM - 1) {
        int last = SPEED_VALUE_NUM - 1;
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
void RPBowCtrlInit(RPBowAimState* pState) {
    RPBowAimParam& rParam = pState->param;
    std::memset(&rParam, 0, sizeof(rParam));

    pState->pSePlayer = new RPBowSequenceActor();
    pState->pSeObject =
        reinterpret_cast<RPBowAimSeObject*>(new RPBowSoundObject());

    rParam.launchOverAngle = 2.28f;
    rParam.launchFrontScale = 0.14f;
    rParam.launchBackScale = 0.57f;
    rParam.field_0x450 = 2.0f;
    rParam.moveStep = 0.1f;
    rParam.turnStep = 0.0015f;
    rParam.zoomMoveStep = 0.05f;
    rParam.zoomTurnStep = 0.0006f;
    rParam.sensitivity = 0.1f;
    rParam.maxAcc = 3.4f;
    rParam.moveLimit = 6.0f;
    rParam.turnLimit = 0.14f;
    rParam.field_0x474 = 0.3f;
    rParam.minSpeed = 1.2f;
    rParam.debugDraw = false;
    rParam.straightSpinRatio = 0.01f;
    rParam.spinPush = nw4r::math::VEC3(-0.22f, 0.0f, -0.22f);
    rParam.spinOffset = nw4r::math::VEC3(-1.0f, 1.0f, 0.0f);
    rParam.field_0x49C = 0.22f;
    rParam.field_0x4A0 = 1.8f;
    rParam.field_0x4A4 = 1.8f;
    rParam.field_0x4A8 = 0.22f;
    rParam.areaFrames = 15;
    rParam.field_0x4B0 = 85.0f;
    rParam.sensitivity = 1.0f;
    rParam.maxAcc = 3.4f;
    rParam.angleMaps.negative.inMin = -90.0f;
    rParam.angleMaps.negative.inMax = -20.0f;
    rParam.angleMaps.negative.outMin = 0.2f;
    rParam.angleMaps.negative.outMax = 1.0f;
    rParam.angleMaps.positive.inMin = 100.0f;
    rParam.angleMaps.positive.inMax = 180.0f;
    rParam.angleMaps.positive.outMin = 1.0f;
    rParam.angleMaps.positive.outMax = 0.1f;
    rParam.liftScale = 0.7f;
    rParam.zoomOutDelay = 50;
    rParam.straightSpinBlend = 0.8f;
    rParam.edgeMargin = 0.7f;
    rParam.pinSideMargin = 0.15f;

    pState->field_0x534 = 0.0f;
}

/**
 * @brief Gets ready for the next throw: clears the aim and the swing
 * @details The aim starts in the middle of the lane and straight ahead.
 *
 * @param center X of the middle of the lane
 */
void RPBowCtrlReset(RPBowAimState* pState, void* pController,
                    RPBowAccAnalyzer* pSwing, RPBowLane* pLane,
                    RPBowAimHolder* pHolder, f32 center, bool isRightHanded) {
    pState->pController = pController;
    pState->pSwing = pSwing;
    pState->pLane = pLane;
    pState->pHolder = pHolder;
    std::memset(&pState->work, 0, sizeof(pState->work));

    pState->work.isRightHanded = isRightHanded;
    RPBowAccAnalyzerResetThrow(pState->pSwing);
    pState->work.center = center;
    pState->work.position = center;
    // As if the zoomed aim ended long ago, so B can start a swing at once
    pState->work.zoomOutFrame = 1000;
    RPBowRemoteResetHoldB(pState->pController);
}

/**
 * @brief Aims with the D-pad until the swing starts
 * @details Left and right move or turn the player, A switches between the two,
 * and up zooms the view.
 *
 * @param checkLane Whether to stop when the player would aim at the edge of the
 * lane. Only Power Throws does
 * @param moveLimit Largest distance from the center, negative for the default
 * @param turnLimit Largest rotation, negative for the default
 *
 * @bug When checkLane stops a turn to the right, the error sound does not play.
 * It does for a turn to the left and for both moves.
 */
void RPBowCtrlUpdateAim(RPBowAimState* pState, BOOL checkLane, f32 moveLimit,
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

    if (pState->work.isSwingStarted) {
        return;
    }

    // Switch between moving and turning
    if (RPBowRemoteIsTriggerAimMode(pState->pController)) {
        pState->work.turnMode = 1 - pState->work.turnMode;
        StartAimSe(SE_TR_AdjModeChange,
                   RPBowRemoteGetChannelFlag(pState->pController));
        StartAimSe(SE_TR_AdjModeChange_TVSP,
                   RPBowRemoteGetChannelFlag(pState->pController));
    }

    // Find out whether the aim reaches the edge of the lane at the foul line,
    // which is 20 in front of the player
    BOOL canLeft = TRUE;
    BOOL canRight = TRUE;
    if (checkLane) {
        f32 c = -(f32)std::cos(pState->work.rotation);
        f32 sn = (f32)std::sin(pState->work.rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        f32 dist = 20.0f;
        f32 slope = dir.x / dir.z;
        f32 room = moveLimit - pState->param.edgeMargin;
        f32 x = -slope * dist + pState->work.position;
        if (x < -room) {
            canLeft = FALSE;
        }
        if (x > room) {
            canRight = FALSE;
        }
    }

    // Move or turn. The steps are smaller in the zoomed view
    BOOL moved = FALSE;
    BOOL hitLimit = FALSE;
    if (pState->work.turnMode == 0) {
        f32 step = pState->work.isZoomed ? pState->param.zoomMoveStep
                                         : pState->param.moveStep;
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
        f32 step = pState->work.isZoomed ? pState->param.zoomTurnStep
                                         : pState->param.turnStep;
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

    // Keep the aim inside the limits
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

    // The error sound plays once, when a limit is reached. The sounds of
    // moving and turning last as long as the button is held and no limit is
    // reached
    u8 wasAtLimit = pState->work.isAtLimit;
    pState->work.isAtLimit = FALSE;
    if (hitLimit) {
        if (!wasAtLimit) {
            StartAimSe(SE_TR_KeyError,
                       RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(SE_TR_KeyError_TVSP,
                       RPBowRemoteGetChannelFlag(pState->pController));
        }
        pState->work.isAtLimit = TRUE;
    } else if (moved) {
        if (pState->work.turnMode == 0) {
            pState->pSePlayer->holdSound(
                static_cast<u32>(SE_LV_StandingPositionAdj),
                RPBowRemoteGetChannelFlag(pState->pController));
            pState->pSePlayer->holdSound(
                static_cast<u32>(SE_LV_StandingPositionAdj_TVSP),
                RPBowRemoteGetChannelFlag(pState->pController));
        } else {
            pState->pSePlayer->holdSound(
                static_cast<u32>(SE_LV_ThrowAngleAdj),
                RPBowRemoteGetChannelFlag(pState->pController));
            pState->pSePlayer->holdSound(
                static_cast<u32>(SE_LV_ThrowAngleAdj_TVSP),
                RPBowRemoteGetChannelFlag(pState->pController));
        }
    }

    // Up turns the zoomed view on and off. B only turns it off
    BOOL toggle = FALSE;
    if (pState->work.isZoomed &&
        (RPBowRemoteIsTriggerUp(pState->pController) ||
         RPBowRemoteIsTriggerB(pState->pController))) {
        toggle = TRUE;
        if (RPBowRemoteIsTriggerB(pState->pController)) {
            pState->work.zoomOutFrame = 0;
        }
    }
    if (!pState->work.isZoomed && RPBowRemoteIsTriggerUp(pState->pController)) {
        toggle = TRUE;
    }

    if (toggle) {
        pState->work.isZoomed = !pState->work.isZoomed;
        pState->work.zoomOutFrame = 0;
        if (pState->work.isZoomed) {
            StartAimSe(SE_TR_CameraYoru,
                       RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(SE_TR_CameraYoru_TVSP,
                       RPBowRemoteGetChannelFlag(pState->pController));
        } else {
            StartAimSe(SE_TR_CameraHiku,
                       RPBowRemoteGetChannelFlag(pState->pController));
            StartAimSe(SE_TR_CameraHiku_TVSP,
                       RPBowRemoteGetChannelFlag(pState->pController));
        }
    }

    if (pState->work.isZoomed) {
        pState->work.zoomOutFrame = 0;
    } else {
        pState->work.zoomOutFrame++;
    }
}

/**
 * @brief Tracks the swing, throws the ball when it is released and then gives
 * it its spin
 */
void RPBowCtrlUpdateSwing(RPBowAimState* pState) {
    f32 c;
    f32 speed;
    f32 twistRow;

    // Until the swing starts, see on which side of the front pin the ball will
    // pass. The spin curves the ball toward the pin
    if (!pState->work.isSwingStarted) {
        c = -(f32)std::cos(pState->work.rotation);
        f32 sn = (f32)std::sin(pState->work.rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        nw4r::math::VEC3 pos(pState->work.position, 0.0f,
                             pState->work.startZ);
        pState->work.passesLeftOfPin = RPBowLaneIsPathLeftOfPins(
            pState->pLane, &pos, &dir,
            pState->work.isRightHanded ? -pState->param.pinSideMargin
                                       : pState->param.pinSideMargin);
    }

    // Give the samples of this frame to the analyzer, the oldest one first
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
    // B also ends the zoomed aim, so it starts no swing for a while after that
    bool held = false;
    if (RPBowRemoteIsHoldB(pState->pController) &&
        pState->work.zoomOutFrame > pState->param.zoomOutDelay) {
        held = true;
    }
    RPBowAccAnalyzerUpdate(pState->pSwing, points, count, held,
                           pState->param.maxAcc, pState->work.isRightHanded);

    f32 power;
    int frame;
    if (RPBowAccAnalyzerGetRumble(pState->pSwing, &power, &frame)) {
        RPBowRemoteStartRumble(pState->pController, power, frame);
    }

    // Start the swing, and pose the player's arm
    if (CheckStarted(pState->pSwing)) {
        reinterpret_cast<RPBowPlayer*>(pState->pHolder)->StartThrow();
        pState->work.isSwingStarted = 1;
        StartAimSe(SE_TR_PushB_forThrow,
                   RPBowRemoteGetChannelFlag(pState->pController));
        StartAimSe(SE_TR_PushB_forThrow_TVSP,
                   RPBowRemoteGetChannelFlag(pState->pController));
    }

    RPBowAimHolder* pHolder = pState->pHolder;
    pHolder->SetSwing(pState->pSwing->track.shownAngle,
                      pState->pSwing->track.phase <=
                          RPBowSwingTrack::EPhase_Backswing,
                      pState->pSwing->track.isReleased);

    // The release angle only counts if the arm has been between -70 and 175
    // degrees since the forward swing began, or since an early release. If not,
    // 175 degrees is used
    if (pState->pSwing->track.phase >= RPBowSwingTrack::EPhase_Forward &&
        pState->pSwing->track.angle > -1.2217295f &&
        pState->pSwing->track.angle < 3.0543237f) {
        pState->work.isAngleValid = 1;
    }

    // The ball stays in the hand until the release
    if (!pState->work.isThrown) {
        nw4r::math::MTX34 mtx;
        RPBowPlayerGetBallMtx(&mtx, pState->pHolder);
        pState->pLane->throwContext.ballMtx = mtx;

        if (pState->pSwing->track.isReleased) {
            if (pState->pSwing->track.speed > pState->param.minSpeed) {
                f32 angle;
                if (pState->work.isAngleValid) {
                    angle = WrapAngle(pState->pSwing->track.releaseAngle);
                } else {
                    angle = 3.0543237f;
                }

                f32 launch = CalcLaunchAngle(pState, angle);
                f32 lc = (f32)std::cos(launch);
                f32 ls = (f32)std::sin(launch);
                nw4r::math::VEC3 vel(0.0f, ls, lc);
                // Released in the backswing: the ball flies backward
                if (pState->pSwing->track.isEarlyRelease) {
                    pState->work.isMisthrown = 1;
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
                // Too slow: the ball only drops
                pState->work.isMisthrown = 1;
                ThrowBall(pState, nw4r::math::VEC3(0.0f, -0.0001f, 0.0f));
            }

            pState->pSeObject->StartSe(SE_TR_Release, 0);
            pState->pSeObject->StartSe(SE_TR_Release_TVSP, 0);
            pState->work.isThrown = 1;
        }
    }

    // Once the twist is known, push the ball at its side to give it spin
    if (!pState->work.isSpinSet && pState->pSwing->track.isPowerReady) {
        speed = pState->pSwing->track.speed;
        twistRow = 10.0f * pState->pSwing->track.twist;
        f32 angleRate = RPBowCtrlGetAngleRate(
            pState, WrapAngle(pState->pSwing->track.releaseAngle));
        f32 amount = RPBowCtrlGetSpin(pState, speed, twistRow);
        amount *= angleRate;
        nw4r::math::VEC3 push = pState->param.spinPush * amount;
        nw4r::math::VEC3 offset = pState->param.spinOffset;

        // The two tests together: mirrored if the path is left of the pin,
        // with either hand
        if (!pState->work.isRightHanded) {
            offset.x *= -1.0f;
            push.x *= -1.0f;
        }
        if ((pState->work.isRightHanded && pState->work.passesLeftOfPin) ||
            (!pState->work.isRightHanded && !pState->work.passesLeftOfPin)) {
            offset.x *= -1.0f;
            push.x *= -1.0f;
        }

        nw4r::math::MTX34 rot;
        nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pState->work.rotation, 0.0f);
        nw4r::math::VEC3TransformNormal(&push, &rot, &push);
        nw4r::math::VEC3TransformNormal(&offset, &rot, &offset);
        pState->pLane->QueueBallPush(&offset, &push);
        pState->work.isSpinSet = 1;
    }

    // A straight throw loses a part of the spin above a limit
    if (pState->pSwing->track.isSideReady && !pState->work.isStraightSet) {
        if (pState->pSwing->track.side == RPBowSwingTrack::ESide_Turned) {
            nw4r::math::VEC3 spin = GetBallSpin(pState->pLane);
            f32 len = nw4r::math::VEC3Len(&spin);
            if (len / pState->pSwing->track.speed >
                pState->param.straightSpinRatio) {
                nw4r::math::VEC3Normalize(&spin, &spin);
                f32 speed = pState->pSwing->track.speed;
                f32 newLen =
                    pState->param.straightSpinBlend *
                        (pState->param.straightSpinRatio * speed - len) +
                    len;
                spin *= newLen;

                f32 blend =
                    GetStraightRate(10.0f * pState->pSwing->track.twist);
                spin = GetBallSpin(pState->pLane) +
                       (spin - GetBallSpin(pState->pLane)) * blend;
                pState->pLane->QueueBallSpin(&spin);
            }
        }
        pState->work.isStraightSet = 1;
    }

    // The sounds of this object come from 40 cm above the player's position
    pState->pSeObject->SetPosition(RPBowPlayerGetWalkPos(pState->pHolder) +
                                   nw4r::math::VEC3(0.0f, 4.0f, 0.0f));
}

/**
 * @brief Tells whether the remote is held still in the pose before the swing
 */
bool RPBowCtrlIsReady(RPBowAimState* pState) {
    return pState->pSwing->track.readyLevel ==
           RPBowSwingTrack::EReadyLevel_Pose;
}

/**
 * @brief Gets the spin of a throw from the spin table, between the rows and
 * the columns too
 *
 * @param column Speed of the swing in G. The table ends at 1 and 7 G
 * @param row 10 * twist
 */
f32 RPBowCtrlGetSpin(void* /* pThis */, f32 column, f32 row) {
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

    for (int i = 0; i < SPIN_ROW_NUM; i++) {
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

    int last = SPIN_ROW_NUM - 1;
    if (rowIdx >= last) {
        return values[last];
    }

    return rowFrac * (values[rowIdx + 1] - values[rowIdx]) + values[rowIdx];
}

#pragma push
#pragma dont_inline on
/**
 * @brief Gets how much of the spin the angle of the arm at the release allows
 * @details All of it from -20 to 100 degrees. Less further up in front (0.2 at
 * -90 degrees) and further back (0.1 at 180 degrees).
 *
 * @param rad Angle of the arm, 0 in front and pi/2 straight down
 */
f32 RPBowCtrlGetAngleRate(const RPBowAimState* pState, f32 rad) {
    f32 deg = 180.0f * rad / 3.14159f;

    if (deg < 0.0f) {
        f32 t = (deg - pState->param.angleMaps.negative.inMin) /
                (pState->param.angleMaps.negative.inMax -
                 pState->param.angleMaps.negative.inMin);
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        return t * (pState->param.angleMaps.negative.outMax -
                    pState->param.angleMaps.negative.outMin) +
               pState->param.angleMaps.negative.outMin;
    }

    f32 t = (deg - pState->param.angleMaps.positive.inMin) /
            (pState->param.angleMaps.positive.inMax -
             pState->param.angleMaps.positive.inMin);
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return t * (pState->param.angleMaps.positive.outMax -
                pState->param.angleMaps.positive.outMin) +
           pState->param.angleMaps.positive.outMin;
}
#pragma pop

/**
 * @brief Draws the debug view of the throw: the angles of the arm, the spin
 * table, the speed table and the sideways areas of the swing
 * @details Only when debugDraw is set. RPBowCtrlInit clears it.
 */
void RPBowCtrlDrawDebug(RPBowAimState* pState) {
    char buf3[256];
    char buf2[256];
    char buf1[256];
    char buf0[256];

    if (!pState->param.debugDraw) {
        return;
    }

    // The angle of the arm now (yellow line), and around it the launch angle
    // and the spin rate for every angle of the arm
    {
        f32 left = 50.0f;
        f32 right = 180.0f;
        f32 top = 300.0f;
        f32 bottom = 430.0f;
        f32 cx = 0.5f * (left + right);
        f32 cy = 0.5f * (top + bottom);

        RPUtlDrawLine(0x60FFFFFF, 8, left, cy, right, cy);
        RPUtlDrawLine(0x60FFFFFF, 8, cx, top, cx, bottom);
        RPUtlDrawRect(0x60FFFFFF, 8, left, top, right, bottom);
        f32 s = (f32)std::sin(pState->pSwing->track.angle);
        f32 c = (f32)std::cos(pState->pSwing->track.angle);
        RPUtlDrawLine(0xFFFFFF00, 24, cx, cy, 60.0f * c + cx, 60.0f * s + cy);

        for (int i = 0; i < 32; i++) {
            f32 a = 2.0f * (3.14159f * (i / 32.0f)) - 3.14159f;
            f32 px = 60.0f * (f32)std::cos(a) + cx;
            f32 py = 60.0f * (f32)std::sin(a) + cy;
            RPUtlDrawFillRect(0xC0FF0000, cx - 2.0f, cy - 2.0f, 2.0f + cx,
                              2.0f + cy);
            // MATCH: no local for the launch angle, and sinf for the sine
            RPUtlDrawLine(
                0xC0FFFFFF, 8, px, py,
                px - 15.0f * (f32)std::cos(CalcLaunchAngle(pState, a)),
                py - 15.0f * sinf(CalcLaunchAngle(pState, a)));
        }

        f32 a;
        a = 0.0f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        RPUtlDrawText(80.0f * c + cx, 80.0f * s + cy, "0", 0xFFFFFFFF, 1, 1.0f);
        a = 1.570795f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        RPUtlDrawText(80.0f * c + cx, 80.0f * s + cy - 5.0f, "90", 0xFFFFFFFF,
                      1, 1.0f);
        a = -1.570795f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        RPUtlDrawText(80.0f * c + cx, 80.0f * s + cy, "-90", 0xFFFFFFFF, 1,
                      1.0f);
        a = -2.9670572f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        RPUtlDrawText(80.0f * c + cx, 80.0f * s + cy - 3.0f, "-180", 0xFFFFFFFF,
                      1, 1.0f);
        a = 3.14159f;
        s = (f32)std::sin(a);
        c = (f32)std::cos(a);
        RPUtlDrawText(80.0f * c + cx, 80.0f * s + cy, "180", 0xFFFFFFFF, 1,
                      1.0f);

        for (int i = 0; i < 64; i++) {
            f32 a = 2.0f * (3.14159f * (i / 64.0f)) - 3.14159f;
            f32 px = 50.0f * (f32)std::cos(a) + cx;
            f32 py = 50.0f * (f32)std::sin(a) + cy;
            u8 c = 255.0f * RPBowCtrlGetAngleRate(pState, a);
            RPUtlDrawFillRect(0xFF000000 | c << 16 | c << 8 | c, px - 3.0f,
                              py - 3.0f, 3.0f + px, 3.0f + py);
        }

        // The angles at the release (dark red) and at the start of the forward
        // swing (pink)
        if (pState->pSwing->track.isReleased) {
            c = (f32)std::cos(WrapAngle(pState->pSwing->track.releaseAngle));
            s = (f32)std::sin(WrapAngle(pState->pSwing->track.releaseAngle));
            RPUtlDrawLine(0xFFA00000, 16, cx, cy, 80.0f * c + cx,
                          80.0f * s + cy);
            s = (f32)std::sin(pState->pSwing->track.topAngle);
            c = (f32)std::cos(pState->pSwing->track.topAngle);
            RPUtlDrawLine(0xFFFF00FF, 16, cx, cy, 80.0f * c + cx,
                          80.0f * s + cy);
        }
    }

    // Spin table: one curve for each speed, and the straight rate (light
    // green). A throw adds its twist, its own curve and its spin
    {
        f32 x0 = 570.0f;
        f32 y0 = 350.0f;
        f32 w = 200.0f;
        f32 h = 330.0f;
        f32 sx = 12.0f;
        f32 sy = 28.0f;

        RPUtlDrawFillRect(0xA0000000, x0 - 80.0f, y0 - h - 50.0f,
                          x0 + w + 50.0f, y0 + 300.0f);
        RPUtlDrawLine(0xFFFFFFFF, 16, x0, y0, x0 + w, y0);
        RPUtlDrawLine(0xFFFFFFFF, 16, x0, y0, x0, y0 - h);

        for (f32 col = 1.0f; col <= 16.0f; col += 1.0f) {
            f32 x;
            f32 y;
            beginDrawLine__12RPUtlLytBaseFUliUc(0xFF808000, 16, 8);
            for (int i = 0; i < 16; i++) {
                f32 t = 16.0f * (i / 16.0f);
                y = y0 - sy * RPBowCtrlGetSpin(pState, col, t);
                x = sx * t + x0;
                RPUtlDrawVertex2D(x, y);
            }
            RPUtlDrawEndLine();
            std::sprintf(buf2, "P=%3.2f", col);
            RPUtlDrawText(x, y, buf2, 0xFFFF00FF, 0, 0.7f);
        }

        beginDrawLine__12RPUtlLytBaseFUliUc(0xFF80FF80, 16, 8);
        for (int i = 0; i < 16; i++) {
            f32 t = 16.0f * (i / 16.0f);
            RPUtlDrawVertex2D(sx * t + x0,
                              y0 - sy * (10.0f * GetStraightRate(t)));
        }
        RPUtlDrawEndLine();

        if (pState->pSwing->track.isPowerReady) {
            f32 x = sx * (10.0f * pState->pSwing->track.twist) + x0;
            RPUtlDrawLine(0xFFFF00FF, 8, x, 30.0f + y0, x, y0 - h);
            std::sprintf(buf3, "%3.2f", 10.0f * pState->pSwing->track.twist);
            RPUtlDrawText(sx * (10.0f * pState->pSwing->track.twist) + x0,
                          36.0f + y0, buf3, 0xFFFF00FF, 1, 1.0f);

            beginDrawLine__12RPUtlLytBaseFUliUc(0xFFFFFF00, 16, 8);
            for (int i = 0; i < 16; i++) {
                f32 t = 16.0f * (i / 16.0f);
                f32 v =
                    RPBowCtrlGetSpin(pState, pState->pSwing->track.speed, t);
                RPUtlDrawVertex2D(sx * t + x0, y0 - sy * v);
            }
            RPUtlDrawEndLine();

            f32 v = RPBowCtrlGetSpin(pState, pState->pSwing->track.speed,
                                     10.0f * pState->pSwing->track.twist);
            RPUtlDrawLine(0xFFFF00FF, 8, x0 - 20.0f, y0 - sy * v, x0 + w,
                          y0 - sy * v);
            std::sprintf(buf3, "%3.2f", v);
            RPUtlDrawText(x0 - 42.0f, y0 - sy * v, buf3, 0xFFFF00FF, 1, 1.0f);
            std::sprintf(buf3, "\x83\x70\x83\x8F\x81\x5B:%3.2f",
                         pState->pSwing->track.speed);
            RPUtlDrawText(0.8f * w + x0, y0 - 30.0f, buf3, 0xFFFF00FF, 1, 1.0f);
        }

        if (pState->pSwing->track.isSideReady &&
            pState->pSwing->track.side == RPBowSwingTrack::ESide_Turned) {
            std::sprintf(
                buf3,
                "\x83\x58\x83\x67\x83\x8C\x81\x5B\x83\x67\x90\xAC\x97\xA7"
                ":%5.2f",
                GetStraightRate(10.0f * pState->pSwing->track.twist));
            RPUtlDrawText(w / 2.0f + x0, y0 - h / 2.0f - 80.0f, buf3,
                          0xFF40FF40, 1, 1.0f);
            // MATCH: the steps of GetStraightRate with locals of this function
            // REVIEW: the first rate or both may be the ones without the inline
            f32 row = 10.0f * pState->pSwing->track.twist;
            int idx = (int)row;
            f32 frac = row - idx;
            f32 y = y0 - sy * (10.0f * GetStraightRateAt(idx, frac));
            RPUtlDrawLine(0xFF40FF40, 8, x0 - 20.0f, y, x0 + w, y);
        }
    }

    // Speed table: speed of the ball for the speed of the swing in G
    {
        f32 x0 = 80.0f;
        f32 y0 = 200.0f;
        f32 w = 200.0f;
        f32 h = 180.0f;
        f32 sx = 12.0f;
        f32 sy = 17.0f;

        RPUtlDrawFillRect(0xA0000000, x0 - 80.0f, y0 - h - 50.0f,
                          x0 + w + 50.0f, y0 + 45.0f);
        RPUtlDrawLine(0xFFFFFFFF, 16, x0, y0, x0 + w, y0);
        RPUtlDrawLine(0xFFFFFFFF, 16, x0, y0, x0, y0 - h);

        beginDrawLine__12RPUtlLytBaseFUliUc(0xFFFFFF00, 32, 8);
        for (int i = 0; i < 32; i++) {
            f32 t = 16.0f * (i / 32.0f);
            RPUtlDrawVertex2D(sx * t + x0, y0 - sy * GetSpeedValue(t));
        }
        RPUtlDrawEndLine();

        if (pState->pSwing->track.isReleased) {
            f32 x = sx * pState->pSwing->track.speed + x0;
            RPUtlDrawLine(0xFFFF00FF, 8, x, 30.0f + y0, x, y0 - h);
            f32 speed = pState->pSwing->track.speed;
            std::sprintf(buf1, "%3.2f", speed);
            RPUtlDrawText(sx * pState->pSwing->track.speed + x0, 36.0f + y0,
                          buf1, 0xFFFF00FF, 1, 1.0f);

            f32 v = GetSpeedValue(pState->pSwing->track.speed);
            RPUtlDrawLine(0xFFFF00FF, 8, x0 - 20.0f, y0 - sy * v, x0 + w,
                          y0 - sy * v);
            std::sprintf(buf1, "%3.2f", v);
            RPUtlDrawText(x0 - 42.0f, y0 - sy * v, buf1, 0xFFFF00FF, 1, 1.0f);
        }
    }

    // The sideways areas of the swing and the judgement
    RPBowAccAnalyzer* pSwing = pState->pSwing;
    if (pSwing->track.isReleased) {
        if (pSwing->track.releaseFrame < pState->param.areaFrames) {
            f32 a1 = pSwing->track.areaNegative;
            f32 a2 = pSwing->track.areaPositive;
            sLastAreas[0] = a1;
            sLastAreas[1] = a2;
        }

        // MATCH: pSwing is an argument that the format does not use
        // REVIEW: maybe left over from an older debug text
        std::sprintf(buf0,
                     "\x96\xCA\x90\xCF\x31:%3.2f  \x96\xCA\x90\xCF\x32:%3.2f",
                     sLastAreas[0], sLastAreas[1], pSwing);
        RPUtlDrawText(570.0f, 400.0f, buf0, 0xFFFFFFFF, 0, 1.0f);
        f32 b = pState->pSwing->track.maxPositiveX;
        f32 a = pState->pSwing->track.maxNegativeX;
        std::sprintf(buf0, "-:%3.2f%%", a / (a + b));
        RPUtlDrawText(570.0f, 420.0f, buf0, 0xFFFFFFFF, 0, 1.0f);

        // "Absolute right", "absolute left", "staged right", "staged left" and
        // "out by the X rate"
        if (pState->work.judge == 1) {
            RPUtlDrawText(570.0f, 440.0f, "\x90\xE2\x91\xCE\x81\x40\x89\x45",
                          0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 2) {
            RPUtlDrawText(570.0f, 440.0f, "\x90\xE2\x91\xCE\x81\x40\x8D\xB6",
                          0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 3) {
            RPUtlDrawText(570.0f, 440.0f, "\x89\x89\x8F\x6F\x81\x40\x89\x45",
                          0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 4) {
            RPUtlDrawText(570.0f, 440.0f, "\x89\x89\x8F\x6F\x81\x40\x8D\xB6",
                          0xFFFFFFFF, 0, 1.0f);
        }
        if (pState->work.judge == 5) {
            RPUtlDrawText(570.0f, 440.0f,
                          "\x82\x77\x83\x8C\x81\x5B\x83\x67\x82\xC5\x83\x41"
                          "\x83\x45\x83\x67",
                          0xFFFFFFFF, 0, 1.0f);
        }
    }
}

/**
 * @brief Does nothing. A debug state of the sequences calls it. The purpose is
 * unknown.
 */
void fn_80320EF8(RPBowAimState* /* pState */) {}

} // extern "C"

// MATCH: the values come after the functions, which read them from memory
extern const s32 SPIN_ROW_NUM = 16;
extern const s32 SPEED_VALUE_NUM = 16;
