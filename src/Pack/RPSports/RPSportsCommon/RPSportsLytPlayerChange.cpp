#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerChange.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

//! The twelve edges of a box, as pairs of a corner and a direction. It is
//! RPUtlBoxShape::Edge in RPUtlCollisionBox.h, and RPTnsWall uses it. Why it is
//! in this file is unknown.
extern const u8 BOX_EDGES[24];
const u8 BOX_EDGES[24] = {0, 2, 1, 4, 2, 3, 3, 1, 4, 4, 5, 2,
                          6, 1, 7, 3, 0, 5, 1, 5, 2, 5, 3, 5};

/**
 * @brief Values of gLayoutSport
 */
enum ELayoutSport { ELayoutSport_Bow, ELayoutSport_Gol };

//! Sport that uses the layouts which Golf and Bowling share (see ELayoutSport).
//! The layout manager of each sport sets it.
s32 gLayoutSport;

//! Message group in sports_message.bmg: "Pro" (or nothing) and the name
static const int MSG_NAME = 23121;

//! Delay of the sound in Bowling (frames). The timer of Bowling starts at 9999
//! and counts up (RPBowDirector.cpp). So the sound only waits after the player
//! has skipped the end of a throw, which sets the timer to 0
//! (RPBowSequenceStandard.cpp)
static const int SE_DELAY = 30;

//! How long the layout stays when it closes without a button (frames)
static const int AUTO_CLOSE_FRAME = 102;

/**
 * @brief Loads the layout and finds its panes
 *
 * @param pAccessor Accessor of playerIntroduction.arc
 * @param pMessage Messages of the sports (sports_message.bmg)
 */
void RPSportsLytPlayerChange::Init(RPSysLytResAccessor* pAccessor,
                                  RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout =
        RPSysLayout::create(NULL, pAccessor, "playerIntroduction_01.brlyt");
    mpAnmIn = mpLayout->createAnmObj(NULL, pAccessor,
                                     "playerIntroduction_01_in_00.brlan");
    mpAnmOut = mpLayout->createAnmObj(NULL, pAccessor,
                                      "playerIntroduction_01_out_00.brlan");
    mpStrapPane = mpLayout->findPane("N_strap_00");

    for (int i = 0; i < LED_MAX; i++) {
        char name[64];
        std::sprintf(name, "P_P%dLED_00", i + 1);
        mpLedPanes[i] = mpLayout->findPane(name);

        mpLedAnms[i][0] = mpLayout->createAnmObj(
            NULL, pAccessor, "playerIntroduction_01_offLED_00.brlan");
        mpLedAnms[i][1] = mpLayout->createAnmObj(
            NULL, pAccessor, "playerIntroduction_01_onLED_00.brlan");
    }

    mpBasePicture = mpLayout->findPicture("p_base_00");
    mpNameText = mpLayout->findTextBox("T_pName_00");
}

/**
 * @brief Closes the layout at once
 */
void RPSportsLytPlayerChange::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();

    mState = EState_Closed;
    mLedStates[3] = -1;
    mLedStates[2] = -1;
    mLedStates[1] = -1;
    mLedStates[0] = -1;

    RPSportsBaseScene::GetInstance()->GetSkipAButton()->Reset();

    mIsAuto = false;
    mWaitTimer = 0;
    mIsSePlayed = false;
}

/**
 * @brief Opens the A button prompt in the corner of the layout
 */
static inline void ShowButton(RPSysLayout* pLayout) {
    RPSportsSkipAButton* p = RPSportsBaseScene::GetInstance()->GetSkipAButton();
    p->Open(pLayout->findPane("N_ABuPosition_00"),
            RPSportsSkipAButton::EMode_All, 0.0f, 0.0f);
}

/**
 * @brief Turns one light of the remote on or off
 *
 * @param pAnms Animations of the lights: off, on
 * @param ppPanes Panes of the lights
 * @param pStates State of each light, or -1 when it has no animation yet
 * @param i Light
 * @param on 1 for on, 0 for off
 */
static inline void UpdateLed(RPSysLytAnmObj* (*pAnms)[2],
                             nw4r::lyt::Pane** ppPanes, s32* pStates, int i,
                             int on) {
    if (on != pStates[i]) {
        if (pStates[i] >= 0) {
            RPSysLayout::unbindAnmObjToPane(pAnms[i][pStates[i]], ppPanes[i],
                                            true);
        }

        RPSysLayout::bindAnmObjToPane(pAnms[i][on], ppPanes[i], true);

        RPSysLytAnmObj* pAnm = pAnms[i][on];
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        pStates[i] = on;
    }
}

/**
 * @brief Runs the states and updates the lights and the name
 *
 * @param pArg State of the game. Uses the player and the timer
 */
void RPSportsLytPlayerChange::Calc(const RPSportsLayoutArg* pArg) {
    // Play the sound once
    if ((mState == EState_In || mState == EState_Wait) && !mIsSePlayed) {
        if (gLayoutSport == ELayoutSport_Gol || pArg->timer > SE_DELAY) {
            u32 playerFlag = 0;
            s32 remote =
                RPSportsPlayerMgr::GetInstance()->GetChannel(pArg->player);

            if (remote == 0) {
                playerFlag = 1 << 0;
            }
            if (remote == 1) {
                playerFlag = 1 << 1;
            }
            if (remote == 2) {
                playerFlag = 1 << 2;
            }
            if (remote == 3) {
                playerFlag = 1 << 3;
            }

            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("SE_TR_Common_Jyunban", playerFlag);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("SE_TR_Common_Jyunban_TVSP",
                                          playerFlag);

            mIsSePlayed = true;
        }
    }

    // Run the state
    switch (mState) {
    case EState_Closed: {
        if (!mIsOpen) {
            break;
        }

        mIsSePlayed = false;
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmIn);

        RPSysLytAnmObj* pAnm = mpAnmIn;
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mLedStates[3] = -1;
        mLedStates[2] = -1;
        mLedStates[1] = -1;
        mLedStates[0] = -1;

        mState = EState_In;
        mpBasePicture->applyPlayerColor(pArg->player);

        // A single player in Golf does not have to press a button
        if (gLayoutSport == ELayoutSport_Gol &&
            RPSportsPlayerMgr::GetInstance()->GetPlayerNum() == 1) {
            mIsAuto = true;
        } else {
            mIsAuto = false;
        }

        mWaitTimer = 0;

        if (!mIsAuto) {
            ShowButton(mpLayout);
        }
        break;
    }

    case EState_In: {
        if (mpAnmIn->isFinished()) {
            mState = EState_Wait;
            RPSportsBaseScene::GetInstance()->GetLytABPress()->Open(
                pArg->player);
        }
        break;
    }

    case EState_Wait: {
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->ClearPlayers();

        // The A and B button prompt comes first. No pause until it is done
        if (!RPSportsBaseScene::GetInstance()->GetLytABPress()->IsFinished()) {
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->SetVisible(0);
            RPSportsBaseScene::GetInstance()->SetPauseEnable(FALSE);
            break;
        }

        mWaitTimer++;
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->SetVisible(1);
        RPSportsBaseScene::GetInstance()->SetPauseEnable(TRUE);
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->AddPlayer(
            pArg->player);

        bool next = false;
        if (!mIsAuto &&
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            next = true;
        }
        if (mIsAuto && mWaitTimer > AUTO_CLOSE_FRAME) {
            next = true;
        }

        if (next) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnmOut);

            RPSysLytAnmObj* pAnm = mpAnmOut;
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(true);

            mLedStates[3] = -1;
            mLedStates[2] = -1;
            mLedStates[1] = -1;
            mLedStates[0] = -1;

            mState = EState_Out;
        }
        break;
    }

    case EState_Out: {
        if (mpAnmOut->isFinished() &&
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsClosed()) {
            mState = EState_Closed;
        }
        break;
    }
    }

    // Turn on the light of the player's remote
    for (int i = 0; i < LED_MAX; i++) {
        int on = 0;
        s32 remote = RPSportsPlayerMgr::GetInstance()->GetChannel(pArg->player);
        if (i == EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                     ->getNthController(remote)
                     ->getChannelID()) {
            on = 1;
        }

        UpdateLed(mpLedAnms, mpLedPanes, mLedStates, i, on);
    }

    // Show the picture of the strap when players have to share a remote
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    bool visible = false;
    s32 num = pPlayerMgr->GetPlayerNum();
    if (pPlayerMgr->GetRemoteNum() < num) {
        visible = true;
    }
    mpStrapPane->SetVisible(visible);

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(pArg->player);
    // MATCH: The call without a use is in the original
    pPlayer->GetName();
    mpNameText->setMessage(mpMessage, MSG_NAME, 0, 2, pPlayer->GetName(),
                           pPlayer->GetProString());

    mpLayout->calc();
}

void RPSportsLytPlayerChange::Draw() {
    mpLayout->draw();
}

bool RPSportsLytPlayerChange::IsClosed() {
    return mState == EState_Closed;
}
