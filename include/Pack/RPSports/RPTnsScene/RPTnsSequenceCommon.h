#ifndef RP_SPORTS_TNS_SEQUENCE_COMMON_H
#define RP_SPORTS_TNS_SEQUENCE_COMMON_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Shared helpers for the phases of the tennis sequences. All names are
// guesses.
//
// The original keys are the line numbers of the calls (they fall as the
// address rises, like the source order does), so they were macros with
// __LINE__. Here the keys are written out.

class RPTnsBall;
class RPTnsPlayer;

// TODO: Replace these views with the headers of the classes

class RPTnsAudience {
public:
    void Watch(const nw4r::math::VEC3* pPos);
    void Settle();
    void Cheer();
    void SetRatio(f32 ratio);
};

class RPTnsCameraNormal {
public:
    u8 _00[0x5C];
    f32 unk5C;  // at 0x5C
    u8 _60[0x70 - 0x60];
    int unk70;  // at 0x70
    u32 mFlags; // at 0x74
};

class RPTnsCameraIntro {
public:
    u8 _00[0x60];
    RPTnsPlayer* mpPlayer; // at 0x60
};

class RPTnsCameraReplay {
public:
    u8 _00[0x60];
    RPTnsBall* mpBall; // at 0x60
};

class RPTnsCameraGameSet {
public:
    void SetLoser(BOOL isLoser);

public:
    u8 _00[0x60];
    BOOL mIsLoser; // at 0x60
    BOOL unk64;    // at 0x64
};

class RPTnsDemoCameraCtrl {
public:
    void SetControl(BOOL isEnable);
    void SetDemo(BOOL isDemo);
};

class RPTnsNameIcon2D : public RPTnsLytBase {
public:
    void Show();
    void Hide();

public:
    u8 _08[0x18 - 0x8];
    int mWaitTime; // at 0x18
    BOOL mIsClamp; // at 0x1C
};

class RPTnsPlayerMoveSelect {
public:
    u8 _00[0x64];
    BOOL unk64; // at 0x64
};

class RPTnsCtrlCpuTrainer {
public:
    enum EParam { EParam_Renzoku, EParam_Neraiuchi, EParam_Max };

    /**
     * @brief How the trainer serves
     */
    struct Param {
        f32 unk0; // at 0x0
        f32 unk4; // at 0x4
        f32 unk8; // at 0x8
        f32 unkC; // at 0xC
    };

    static Param sParams[EParam_Max];
    /**
     * @brief Parameters of the current training, set by its sequence
     */
    static Param* spParam;
};

/**
 * @brief Tests whether the current phase passes this key for the first time
 */
static inline BOOL IsFirst(int key) {
    return RPTnsMain::GetInstance()->GetSequenceManager()->IsFirst(key);
}

/**
 * @brief Tests whether the current phase still has to wait
 *
 * @param key Unique key
 * @param frames Length of the wait
 */
static inline BOOL Wait(int key, int frames) {
    return RPTnsMain::GetInstance()->GetSequenceManager()->Wait(key, frames);
}

/**
 * @brief Changes the phase on the next frame
 */
static inline void SetNextPhase(int phase) {
    RPTnsMain::GetInstance()->GetSequenceManager()->SetNextPhase(phase);
}

/**
 * @brief Gets the color of the fades
 * @details A literal returned by value gives every fade its own constant,
 * placed with the constants of the function that uses it.
 */
static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

/**
 * @brief Starts a fade from the current picture through white
 */
static inline void StartWhiteFade(RPSportsWipeText3D* pWipe, u8 target,
                                  int speed) {
    pWipe->StartFade(target, speed, GetWhite());
}

/**
 * @brief Rounds a value to the nearest integer
 */
static inline int Round(f32 x) {
    return x >= 0.0f ? static_cast<int>(0.5f + x) : static_cast<int>(x - 0.5f);
}

/**
 * @brief Ends an event of the fitness test
 *
 * @param score Score (0-1)
 */
static inline void FinishPhysical(f32 score) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    f32 points = 1000.0f * score;
    pStaticMem->SetCurrentPhysicalScore(Round(points));
    pStaticMem->ChangePhysicalScene();
}

/**
 * @brief Leaves the phase function while a condition is true, until it has been
 * false once
 *
 * @param KEY Unique key
 * @param COND Condition
 */
#define TNS_WAIT_WHILE(KEY, COND)                                              \
    if (RPTnsMain::GetInstance()->GetSequenceManager()->IsCounterOn(KEY)) {    \
        BOOL isWait = COND;                                                    \
        if (isWait) {                                                          \
            return;                                                            \
        }                                                                      \
        RPTnsMain::GetInstance()->GetSequenceManager()->SetCounter(KEY,        \
                                                                   isWait);    \
    }

/**
 * @brief Leaves the phase function until a condition has been true once
 *
 * @param KEY Unique key
 * @param COND Condition
 */
#define TNS_WAIT_UNTIL(KEY, COND) TNS_WAIT_WHILE(KEY, !(COND))

//! @}

#endif
