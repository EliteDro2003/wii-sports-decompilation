#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPKernel/RPSysMessageWinMgr.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
// MATCH: The order of these five sets the order of the vtables
#include <Pack/RPSports/RPGolScene/RPGolSequenceDebug.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceStroke.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceOnepat.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceNearpin.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceTarget.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

RPGolSequenceManager* RPGolSequenceManager::spInstance;

//! Buttons that restart the time of the guide: all but A, plus, minus and Home
static const u32 BUTTON_ANY =
    EGG::cCORE_BUTTON_LEFT | EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_BUTTON_DOWN |
    EGG::cCORE_BUTTON_UP | EGG::cCORE_BUTTON_2 | EGG::cCORE_BUTTON_1 |
    EGG::cCORE_BUTTON_B;

//! Frames without a button until the A button icon appears
static const int GUIDE_WAIT_FRAME = 900;

//! Message group of the guide: aim, change clubs
static const u32 MESSAGE_GUIDE = 0x5A5E;
//! Message group of the guide on the green: aim, read green, change camera
static const u32 MESSAGE_GUIDE_GREEN = 0x5A5F;

static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

void RPGolSequenceManager::CreateInstance() {
    spInstance = new RPGolSequenceManager();
}

void RPGolSequenceManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolSequenceManager::RPGolSequenceManager() {
    mpDebug = new RPGolSequenceDebug();
    mpStroke = new RPGolSequenceStroke();
    mpOnepat = new RPGolSequenceOnepat();
    mpNearpin = new RPGolSequenceNearpin();
    mpTarget = new RPGolSequenceTarget();
}

RPGolSequenceManager::~RPGolSequenceManager() {}

/**
 * @brief Selects the first phase for the mode
 */
void RPGolSequenceManager::Reset() {
    if (IsStrokeMode()) {
        mpCurrent = &mpStroke->mHoleStart;
    } else if (RPGolConfig::GetInstance()->IsOnepat()) {
        mpCurrent = &mpOnepat->mStart;
    } else if (RPGolConfig::GetInstance()->IsNearpin()) {
        mpCurrent = &mpNearpin->mStart;
    } else if (RPGolConfig::GetInstance()->IsTarget()) {
        mpCurrent = &mpTarget->mStart;
    } else {
        mpCurrent = &mpDebug->mStart;
    }

    mpCurrent->Reset();
    mpNext = NULL;
    mFrame = 0;

    StartGuide(false);
    RPGolLayoutManager::GetInstance()->GetArg()->mIsAButton = false;
}

void RPGolSequenceManager::LoadResource() {}

//! The phase starts on the next Calc
void RPGolSequenceManager::SetNext(RPGolPhaseBase* pPhase) {
    spInstance->mpNext = pPhase;
}

/**
 * @brief Runs the current phase, after a change to the next one
 */
void RPGolSequenceManager::Calc() {
    if (mpNext != NULL) {
        mpCurrent = mpNext;
        mpNext = NULL;
        mpCurrent->Reset();
    }

    mpCurrent->Calc();
    mFrame++;
}

/**
 * @brief Sets the points of a shot in the target practice
 *
 * Only the first target of a shot counts.
 *
 * @param rPos Position of the ball
 * @param score Points
 * @param target Index of the target
 */
void RPGolSequenceManager::HitTarget(const RPGolVec3& rPos, int score,
                                     int target) {
    RPGolSequenceTarget* pTarget = spInstance->mpTarget;
    if (!pTarget->IsScored()) {
        pTarget->SetScore(score, rPos, target);
    }
}

/**
 * @brief Starts the guide for a shot
 *
 * @param open Whether to open the message at once. This is only for a player
 * with a low skill level, and for the first play of a training event.
 */
void RPGolSequenceManager::StartGuide(bool open) {
    RPGolSequenceManager* pManager = spInstance;

    pManager->mGuideTimer = 0;
    pManager->mIsGuideOpen = open;

    BOOL first =
        RPGolConfig::IsTraining() &&
        RPSportsPlayerMgr::GetInstance()
                ->GetPlayer(
                    RPGolPlayerManager::GetInstance()->GetCurrentIndex())
                ->GetTrainingPlayCount() == 0;

    if (open &&
        (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mIsLowSkill ||
         first)) {
        pManager->mGuideState = EGuide_Open;
    } else {
        pManager->mGuideState = EGuide_Idle;
        RPGolLayoutManager::GetInstance()->GetArg()->mIsAButton = false;
    }
}

static inline EGG::CoreController* GetController() {
    return RPGolPlayerManager::GetInstance()
        ->GetCurrentPlayer()
        ->GetController();
}

/**
 * @brief Updates the guide while the player prepares the shot
 *
 * While the message is open, the player can not address the ball. A button
 * closes it, or the shot does.
 */
void RPGolSequenceManager::CalcGuide() {
    RPGolSequenceManager* pManager = spInstance;

    // Close the message
    if (pManager->mGuideState == EGuide_End) {
        RPSysMessageWinMgr* pWindow = RP_GET_INSTANCE(RPSysMessageWinMgr);
        if (pWindow->isActive()) {
            if (pWindow->isWait()) {
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_COMMON_win_CLOSE);
            }
            pWindow->close();
        } else {
            pManager->mGuideState = EGuide_Idle;
            pManager->mGuideTimer = 0;
        }
        return;
    }

    // The player has hit the ball
    if (!RPGolPlayerManager::GetInstance()->IsReady()) {
        if (RP_GET_INSTANCE(RPSysMessageWinMgr)->isActive()) {
            pManager->mGuideState = EGuide_End;
        }
        return;
    }

    switch (pManager->mGuideState) {
    case EGuide_Idle:
        // Wait until the player does not know what to do
        if (!RPGolPlayerManager::GetInstance()
                 ->GetCurrentPlayer()
                 ->mIsLowSkill) {
            break;
        }
        if (++pManager->mGuideTimer > GUIDE_WAIT_FRAME) {
            RPGolLayoutManager::GetInstance()->GetArg()->mIsAButton = true;
            pManager->mGuideState = EGuide_AButton;
        }
        if (GetController()->down(BUTTON_ANY)) {
            pManager->mGuideTimer = 0;
        }
        break;

    case EGuide_AButton:
        if (GetController()->upTrigger(EGG::cCORE_BUTTON_A)) {
            pManager->mGuideState = EGuide_Release;
        }
        break;

    case EGuide_Release:
        if (GetController()->upTrigger(EGG::cCORE_BUTTON_A)) {
            RPGolPlayerManager::GetInstance()->DisableShot();
            pManager->mGuideState = EGuide_Open;
        }
        break;

    case EGuide_Open: {
        BOOL green = RPGolPlayerManager::GetInstance()
                         ->GetCurrentPlayer()
                         ->IsOnGreen();
        u32 group = green ? MESSAGE_GUIDE_GREEN : MESSAGE_GUIDE;
        RPGolLayoutManager::GetInstance()->GetArg()->mIsAButton = true;

        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setWindow(RPSysMessageWinMgr::EWindowType_B,
                        RPSysMessageWinMgr::EPosition_0);
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), group, 0);
        RP_GET_INSTANCE(RPSysMessageWinMgr)->open(false, 0);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
        pManager->mGuideState = EGuide_Message;
        break;
    }

    case EGuide_Message:
        RPGolPlayerManager::GetInstance()->StartWait();
        if (GetController()->downTrigger(BUTTON_ANY | EGG::cCORE_BUTTON_A)) {
            RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
            RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_CLOSE);
            RPGolLayoutManager::GetInstance()->GetArg()->mIsAButton = false;
            RPGolPlayerManager::GetInstance()->EnableShot();
            pManager->mGuideState = EGuide_End;
            pManager->mIsGuideOpen = false;
        } else if (pManager->mIsGuideOpen) {
            RPGolBallManager::GetInstance()->KeepBalloons();
        }
        break;
    }
}

BOOL RPGolSequenceManager::IsGuideEnd() {
    return spInstance->mGuideState == EGuide_End;
}

BOOL RPGolSequenceManager::IsGuideIdle() {
    return spInstance->mGuideState == EGuide_Idle;
}

void RPGolSequenceManager::ResetFrame() {
    spInstance->mFrame = 0;
}

int RPGolSequenceManager::GetFrame() {
    return spInstance->mFrame;
}
