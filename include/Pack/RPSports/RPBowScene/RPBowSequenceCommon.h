#ifndef RP_SPORTS_BOW_SEQUENCE_COMMON_H
#define RP_SPORTS_BOW_SEQUENCE_COMMON_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>

//! @addtogroup rp_bow
//! @{

// NOTE: The three game flows (RPBowSequenceStandard, RPBowSequenceNagitaoshi
// and RPBowSequenceChallenge) share these types. No official symbols exist for
// them, so all names are guesses.

/**
 * @brief Sound actor of a game flow, with eight handles and no 3D position
 * @details Every new virtual comes in three variants: u32, unsigned int and
 * const char*. Only the ones used by the game flows are named.
 */
class RPBowSequenceActor : public TRPSndAudioActorBaseWithHandles<4, 4> {
public:
    RPBowSequenceActor() : TRPSndAudioActorBaseWithHandles<4, 4>(1) {}
    virtual ~RPBowSequenceActor(); // at 0x8

    virtual void stopSound(u32 id, int frames);            // at 0xC
    virtual void stopSound(unsigned int id, int frames);   // at 0x10
    virtual void stopSound(const char* pName, int frames); // at 0x14
    virtual void stopAllSound(int frames);                 // at 0x18

    virtual void setActorVolume(f32 volume, int frames); // at 0x1C
    virtual void update();                               // at 0x20

    virtual void VF_0x38();         // at 0x38
    virtual void VF_0x3C();         // at 0x3C
    virtual void VF_0x40();         // at 0x40
    virtual void VF_0x44();         // at 0x44
    virtual void VF_0x48();         // at 0x48
    virtual void StartSound(u32 id); // at 0x4C
    virtual void VF_0x50();         // at 0x50
    virtual void VF_0x54();         // at 0x54
    virtual void VF_0x58();         // at 0x58
    virtual void VF_0x5C();         // at 0x5C
    virtual void VF_0x60();         // at 0x60

    u32 field_0x68; // at 0x68
};

/**
 * @brief Which layouts are shown. Closing a layout sets the done flag.
 */
struct RPBowSequenceUi {
    bool introHint; // at 0x0
    bool nextHint;  // at 0x1
    bool turnMark;  // at 0x2
    bool aimHint;   // at 0x3
    bool field_0x4; // at 0x4
    bool field_0x5; // at 0x5
    u8 idleHint;    // at 0x6
    bool scoreHint; // at 0x7
    bool failHint;  // at 0x8
    bool field_0x9; // at 0x9
    bool field_0xA; // at 0xA
    bool field_0xB; // at 0xB
    bool startHint; // at 0xC
    bool throwHint; // at 0xD
    u8 field_0xE;   // at 0xE
    bool endHint;   // at 0xF
    u8 _10;
    bool stageHint; // at 0x11
    u8 visible;     // at 0x12
    bool turnHint;  // at 0x13
    bool nextLaneHint;     // at 0x14
    u8 _15;
    bool trainingEndHint;  // at 0x16
    bool field_0x17;  // at 0x17
    u8 _18;
    bool field_0x19;  // at 0x19
    bool perfectHint; // at 0x1A
    bool completeHint; // at 0x1B
    u8 waitHint;      // at 0x1C
    bool resultHint;  // at 0x1D
    bool strikeHint;  // at 0x1E
    bool field_0x1F;  // at 0x1F
    bool replayHint;  // at 0x20
    u8 modeHint;      // at 0x21
    u8 done;          // at 0x22
    bool field_0x23;  // at 0x23
    u8 _24;
    bool turnMode; // at 0x25
    bool strikeWipe; // at 0x26
    u8 _27[0x5];
    u8 fast; // at 0x2C
    u8 _2D[0x2];
    u8 ready; // at 0x2F
    u8 _30[0x4C];
    int remote; // at 0x7C

    void SetTurnMark(bool value) {
        turnMark = value;
        done = 0;
    }
    void SetAimHint(bool value) {
        aimHint = value;
        done = 0;
    }
    void SetIdleHint(bool value) {
        idleHint = value;
        done = 0;
    }
    void SetScoreHint(bool value) {
        scoreHint = value;
        done = 0;
    }
    void SetFailHint(bool value) {
        failHint = value;
        done = 0;
    }
    void SetStartHint(bool value) {
        startHint = value;
        done = 0;
    }
    void SetThrowHint(bool value) {
        throwHint = value;
        done = 0;
    }
    void SetEndHint(bool value) {
        endHint = value;
        done = 0;
    }
    void SetStageHint(bool value) {
        stageHint = value;
        done = 0;
    }
    void SetTurnHint(bool value) {
        turnHint = value;
        done = 0;
    }
    void SetWaitHint(bool value) {
        waitHint = value;
        done = 0;
    }
    void SetResultHint(bool value) {
        resultHint = value;
        done = 0;
    }
    void SetNextLaneHint(bool value) {
        nextLaneHint = value;
        done = 0;
    }
    void SetTrainingEndHint(bool value) {
        trainingEndHint = value;
        done = 0;
    }
    void SetCompleteHint(bool value) {
        completeHint = value;
        done = 0;
    }
    void SetClearHint(bool value) {
        field_0x17 = value;
        done = 0;
    }
    void SetUnusedHint(bool value) {
        field_0x19 = value;
        done = 0;
    }
    void SetMissHint(bool value) {
        perfectHint = value;
        done = 0;
    }
    void SetNextHint(bool value) {
        nextHint = value;
        done = 0;
    }
    void SetField4(bool value) {
        field_0x4 = value;
        done = 0;
    }
    void SetField5(bool value) {
        field_0x5 = value;
        done = 0;
    }
    void SetStrikeWipe(bool value) {
        strikeWipe = value;
        done = 0;
    }
    void SetModeHint(bool value, bool mode) {
        modeHint = value;
        turnMode = mode;
        done = 0;
    }
};

/**
 * @brief The controllers of all players
 */
struct RPBowSequenceControllers {
    u8 _00[0x8];
    u8 enabled; // at 0x8
    u8 _09[0x3];
    s32 directions[4]; // at 0xC
};

/**
 * @brief The aim state (BowlerContext) as the game flows use it
 */
struct RPBowSequenceAim {
    u8 _00[0x4E8];
    f32 ballSize; // at 0x4E8
    f32 rotation; // at 0x4EC
    f32 position; // at 0x4F0
    int turnMode; // at 0x4F4
    u8 locked;    // at 0x4F8
    u8 thrown;    // at 0x4F9
    u8 released;  // at 0x4FA
    u8 _4FB[0x11];
    u8 fast; // at 0x50C

    void SetPose(f32 pos, f32 rot) {
        position = pos;
        rotation = rot;
    }

    f32 GetPosition() const {
        return position;
    }
    f32 GetRotation() const {
        return rotation;
    }
    u8 IsFast() const {
        return fast;
    }
};

/**
 * @brief Fields of the camera that the game flows write
 */
struct RPBowSequenceCamera {
    u8 _00[0x194];
    f32 blend;    // at 0x194
    f32 position; // at 0x198
    f32 rotation; // at 0x19C
    s32 target;   // at 0x1A0
    u8 _1A4[0x4];
    u8 fast; // at 0x1A8
    u8 _1A9[0x8B];
    int field_0x234; // at 0x234
    u8 _238[0x110];
    u8 follow; // at 0x348
};

static inline void SetCamState(RPBowCamera* pCam, int state) {
    if (pCam->state != state) {
        pCam->state = (BowlingCameraStates)state;
        pCam->counter = -1;
        pCam->animFinished = false;
    }
}

static inline RPBowSequenceCamera* CamFields(RPBowCamera* pCam) {
    return reinterpret_cast<RPBowSequenceCamera*>(pCam);
}

/**
 * @brief Gets a ball model
 */
static inline RPBowBallModel* GetBall(RPBowObjManager* pObjMgr, int idx) {
    return pObjMgr->entities.balls[idx];
}

extern "C" {
void fn_80322B68(RPBowSequenceAim* pAim, BOOL checkLane, f32 moveLimit,
                 f32 turnLimit);
void fn_8032212C(RPBowSequenceAim* pAim);
bool fn_80322114(RPBowSequenceAim* pAim);
f32 fn_80347A80(RPBowSequenceControllers* pCtrl);
bool fn_803479A8(RPBowSequenceControllers* pCtrl);
bool fn_80347898(RPBowSequenceControllers* pCtrl);
bool fn_80347808(RPBowSequenceControllers* pCtrl);
bool fn_803477C0(RPBowSequenceControllers* pCtrl);
bool fn_80347778(RPBowSequenceControllers* pCtrl);
bool fn_803478E0(RPBowSequenceControllers* pCtrl);
bool fn_80347A38(RPBowSequenceControllers* pCtrl);
}

/**
 * @brief Points the throw line along the current aim
 */
static inline void SetGuideAim(RPBowThrowLine* pGuide, f32 x, f32 angle,
                               bool turning, u8 fast, f32 center, f32 width) {
    pGuide->mStartX = x;
    pGuide->mAngle = angle;
    pGuide->mActiveModelIndex = !turning;
    *reinterpret_cast<u8*>(&pGuide->unk_0x5C) = fast;
    pGuide->mLimitCenter = center;
    pGuide->mLimitWidth = width;
}

/**
 * @brief Fills a matrix from twelve values
 */
static inline void SetPinMtx(nw4r::math::MTX34& m, f32 _00, f32 _01, f32 _02,
                             f32 _03, f32 _10, f32 _11, f32 _12, f32 _13,
                             f32 _20, f32 _21, f32 _22, f32 _23) {
    m._00 = _00;
    m._01 = _01;
    m._02 = _02;
    m._03 = _03;
    m._10 = _10;
    m._11 = _11;
    m._12 = _12;
    m._13 = _13;
    m._20 = _20;
    m._21 = _21;
    m._22 = _22;
    m._23 = _23;
}

/**
 * @brief Fills pOut with pin i's pose, or the identity if there is no such pin
 */
static inline nw4r::math::MTX34* GetPinMtx(const RPBowLane* pLane, int i,
                                           int num,
                                           nw4r::math::MTX34* pOut) {
    if (i >= num) {
        nw4r::math::MTX34 identity;
        PSMTXIdentity(identity);
        *pOut = identity;
        return pOut;
    }
    const PhysicsBodyState& st = pLane->pPinManager->pPinBodies[i]->state;
    SetPinMtx(*pOut, st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
              st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
              st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
    return pOut;
}

/**
 * @brief Tells whether the player touched the controller
 */
static inline bool HasInput(RPBowSequenceControllers* pCtrl) {
    if (fn_80347A80(pCtrl) > 250.0f) {
        return true;
    }
    return fn_803479A8(pCtrl) || fn_80347898(pCtrl) || fn_80347808(pCtrl) ||
           fn_803477C0(pCtrl) || fn_80347778(pCtrl) || fn_803478E0(pCtrl) ||
           fn_80347A38(pCtrl);
}

//! @}

#endif
