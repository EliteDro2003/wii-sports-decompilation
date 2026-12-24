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
#include <Pack/RPSports/RPBowScene/RPBowSequenceActor.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>

//! @addtogroup rp_bow
//! @{

// NOTE: The three game flows (RPBowSequenceStandard, RPBowSequenceNagitaoshi
// and RPBowSequenceChallenge) share these types. No official symbols exist for
// them, so all names are guesses.

//! Views of the scene that the game flows draw into. RPBowScene creates them
enum {
    VIEW_SCENE = 1, //!< 3D view of the alley
    VIEW_DEBUG = 4  //!< Debug text
};

//! Counts of a game flow's idleCount, in frames
enum {
    //! The guidance shows after this time without an input
    GUIDANCE_DELAY = 300,
    //! An input hides it again only after this count
    GUIDANCE_MIN_COUNT = 390,
    //! Same as GUIDANCE_DELAY, for a player with a skill level below 1. The
    //! D-pad and the buttons do not restart this one
    GUIDANCE_DELAY_BEGINNER = 40
};

/**
 * @brief What a game flow asks the director (RPBowDirector) to show
 * @details The same memory as RPBowGameModeState, which describes each request.
 * RPBowScene owns it. Every setter clears the done flag. The director sets the
 * flag when the current layout or caption is over.
 */
struct RPBowSequenceUi {
    bool showPlayerRecord;    // at 0x0
    bool showFullScore;       // at 0x1
    bool showShortScore;      // at 0x2
    bool showPins;            // at 0x3
    bool showPlayerChange;    // at 0x4
    bool field_0x5;           // at 0x5, set with showPlayerChange, not read
    u8 showGuidance;          // at 0x6
    bool isThrowResult;       // at 0x7, the training games set it, not read
    bool showTutorial;        // at 0x8
    bool showScorecard;       // at 0x9
    bool startResult;         // at 0xA
    bool showGameOver;        // at 0xB
    bool showNagitaoshiIntro; // at 0xC
    bool showNagitaoshi;      // at 0xD
    u8 showDebugNagitaoshi;   // at 0xE
    bool isNagitaoshiEnd;     // at 0xF, not read
    u8 _10;
    bool showNagitaoshiStage; // at 0x11
    u8 showChallengeIntro;    // at 0x12
    bool showCount;           // at 0x13
    bool showChallengeStage;  // at 0x14
    u8 _15;
    bool isChallengeEnd;      // at 0x16, not read
    bool showNiceThrow;       // at 0x17
    u8 _18;
    bool showPerfect;         // at 0x19
    bool showMiss;            // at 0x1A
    bool showChallengeClear;  // at 0x1B
    u8 showStartCaption;      // at 0x1C
    bool showFinishCaption;   // at 0x1D
    bool playStrike;          // at 0x1E
    bool showSpare;           // at 0x1F
    bool showDownNum;         // at 0x20
    u8 showMoveExplain;       // at 0x21
    u8 done;                  // at 0x22
    bool skipAnm;             // at 0x23
    u8 _24;
    bool isTurnMode;          // at 0x25
    bool showStrike;          // at 0x26
    u8 _27[0x5];
    u8 isAimZoomed;           // at 0x2C
    u8 _2D[0x2];
    u8 isSwingReady;          // at 0x2F
    u8 _30[0x4C];
    int channelFlag;          // at 0x7C, from RPBowRemoteGetChannelFlag

    void SetShowShortScore(bool value) {
        showShortScore = value;
        done = 0;
    }
    void SetShowPins(bool value) {
        showPins = value;
        done = 0;
    }
    void SetShowGuidance(bool value) {
        showGuidance = value;
        done = 0;
    }
    void SetThrowResult(bool value) {
        isThrowResult = value;
        done = 0;
    }
    void SetShowTutorial(bool value) {
        showTutorial = value;
        done = 0;
    }
    void SetShowNagitaoshiIntro(bool value) {
        showNagitaoshiIntro = value;
        done = 0;
    }
    void SetShowNagitaoshi(bool value) {
        showNagitaoshi = value;
        done = 0;
    }
    void SetNagitaoshiEnd(bool value) {
        isNagitaoshiEnd = value;
        done = 0;
    }
    void SetShowNagitaoshiStage(bool value) {
        showNagitaoshiStage = value;
        done = 0;
    }
    void SetShowCount(bool value) {
        showCount = value;
        done = 0;
    }
    void SetShowStartCaption(bool value) {
        showStartCaption = value;
        done = 0;
    }
    void SetShowFinishCaption(bool value) {
        showFinishCaption = value;
        done = 0;
    }
    void SetShowChallengeStage(bool value) {
        showChallengeStage = value;
        done = 0;
    }
    void SetChallengeEnd(bool value) {
        isChallengeEnd = value;
        done = 0;
    }
    void SetShowChallengeClear(bool value) {
        showChallengeClear = value;
        done = 0;
    }
    void SetShowNiceThrow(bool value) {
        showNiceThrow = value;
        done = 0;
    }
    void SetShowPerfect(bool value) {
        showPerfect = value;
        done = 0;
    }
    void SetShowMiss(bool value) {
        showMiss = value;
        done = 0;
    }
    void SetShowFullScore(bool value) {
        showFullScore = value;
        done = 0;
    }
    void SetShowPlayerChange(bool value) {
        showPlayerChange = value;
        done = 0;
    }
    void SetField5(bool value) {
        field_0x5 = value;
        done = 0;
    }
    void SetShowStrike(bool value) {
        showStrike = value;
        done = 0;
    }
    /**
     * @brief Shows or hides the controls for moving and turning
     *
     * @param value Whether to show them
     * @param turning Whether the D-pad turns the player and does not move them
     */
    void SetShowMoveExplain(bool value, bool turning) {
        showMoveExplain = value;
        isTurnMode = turning;
        done = 0;
    }
};

/**
 * @brief The Wii Remote of the current player, as the game flows use it
 * @details The same memory as RPBowRemote in RPBowRemote.cpp. RPBowScene owns
 * it.
 */
struct RPBowSequenceControllers {
    u8 _00[0x8];
    u8 enabled; // at 0x8, off: no button counts
    u8 _09[0x3];
    s32 ballTypes[4]; // at 0xC, ball model of each player
};

/**
 * @brief The aim of the current player, as the game flows use it
 * @details The same memory as RPBowAimState in RPBowCtrl.cpp. RPBowScene owns
 * it.
 */
struct RPBowSequenceAim {
    u8 _00[0x4E8];
    f32 startZ;        // at 0x4E8, Z of the player
    f32 rotation;      // at 0x4EC, in radians, positive to the right
    f32 position;      // at 0x4F0, X of the player
    int turnMode;      // at 0x4F4, the D-pad turns (1) or moves (0)
    u8 isSwingStarted; // at 0x4F8, B was pressed, no more aiming
    u8 isThrown;       // at 0x4F9, also after a failed throw
    u8 isMisthrown;    // at 0x4FA, thrown backward or dropped
    u8 _4FB[0x11];
    u8 isZoomed; // at 0x50C, aims with a closer view of the pins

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
    u8 IsZoomed() const {
        return isZoomed;
    }
};

/**
 * @brief The fields of RPBowCamera that the game flows write
 * @details RPBowCamera has them in ctSub, except the last one.
 */
struct RPBowSequenceCamera {
    u8 _00[0x194];
    f32 thrown;         // at 0x194, 1.0 once the ball rolls, else 0.0
    f32 aimPosition;    // at 0x198, X of the player from the middle of the lane
    f32 aimRotation;    // at 0x19C, in radians
    s32 followFovStage; // at 0x1A0, stage of Power Throws, else -1
    u8 _1A4[0x4];
    u8 isZoomed; // at 0x1A8
    u8 _1A9[0x8B];
    int shakeFrame; // at 0x234, 0 while there is no shake, 1 starts it
    u8 _238[0x110];
    u8 followBallBehind; // at 0x348, look back after a throw to the back
};

/**
 * @brief Changes what the camera shows, unless it shows that already
 *
 * @param state One of BowlingCameraStates
 */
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

static inline RPBowBallModel* GetBall(RPBowObjManager* pObjMgr, int idx) {
    return pObjMgr->entities.balls[idx];
}

extern "C" {
void RPBowCtrlUpdateAim(RPBowSequenceAim* pAim, BOOL checkLane, f32 moveLimit,
                        f32 turnLimit);
void RPBowCtrlUpdateSwing(RPBowSequenceAim* pAim);
bool RPBowCtrlIsReady(RPBowSequenceAim* pAim);
f32 RPBowRemoteGetSkillLevel(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsHoldB(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsHoldUp(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsHoldDown(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsHoldLeft(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsHoldRight(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsTrigger1Or2(RPBowSequenceControllers* pCtrl);
bool RPBowRemoteIsTriggerAimMode(RPBowSequenceControllers* pCtrl);
}

/**
 * @brief Points the throw line along the current aim
 *
 * @param x X of the player
 * @param angle Direction of the throw, in radians
 * @param turning Whether the D-pad turns the player and does not move them. The
 * line starts with a different arrow for each
 * @param isZoomed Whether the aim is zoomed. The line does not use it
 * @param center X of the middle of the lane
 * @param width Half the width in which the line shows. Its part close to the
 * player always shows
 */
static inline void SetGuideAim(RPBowThrowLine* pGuide, f32 x, f32 angle,
                               bool turning, u8 isZoomed, f32 center,
                               f32 width) {
    pGuide->mStartX = x;
    pGuide->mAngle = angle;
    pGuide->mActiveModelIndex = !turning;
    *reinterpret_cast<u8*>(&pGuide->unk_0x5C) = isZoomed;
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
 *
 * @param num Number of pins on the lane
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
 * @brief Tests whether the player does something, which keeps the guidance away
 * @details It is always true for a player with a skill level above 250, so they
 * do not get the guidance.
 */
static inline bool HasInput(RPBowSequenceControllers* pCtrl) {
    if (RPBowRemoteGetSkillLevel(pCtrl) > 250.0f) {
        return true;
    }
    return RPBowRemoteIsHoldB(pCtrl) || RPBowRemoteIsHoldUp(pCtrl) ||
           RPBowRemoteIsHoldDown(pCtrl) || RPBowRemoteIsHoldLeft(pCtrl) ||
           RPBowRemoteIsHoldRight(pCtrl) || RPBowRemoteIsTrigger1Or2(pCtrl) ||
           RPBowRemoteIsTriggerAimMode(pCtrl);
}

//! @}

#endif
