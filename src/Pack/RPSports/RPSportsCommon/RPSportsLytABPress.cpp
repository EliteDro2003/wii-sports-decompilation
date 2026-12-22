#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysKokeshi.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

//! How long the result is shown before the out animation
static const int CLOSE_WAIT = 60;

// The functions are written in reverse address order (-inline deferred).

void RPSportsLytABPress::Configure(bool kokeshi) {
    for (int i = 0; i < PLAYER_MAX; i++) {
        Player* pPlayer = &mPlayers[i];

        if (kokeshi) {
            RPSysKokeshiGenInfo info;
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetPlayerNo(i);
            pPlayer->pKokeshi = new RPSysKokeshi(&info);
        } else {
            pPlayer->pKokeshi = NULL;
        }
    }
}

void RPSportsLytABPress::Init(EGG::Archive* pArchive, RPSysMessage* pMessage,
                              int kokeshi) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, "ABPress.arc"),
        NULL);

    mpLayout = RPSysLayout::create(NULL, pAccessor, "ABPress_00.brlyt");

    for (int i = 0; i < ERoot_Max; i++) {
        mRoots[i].pAnmIn =
            mpLayout->createAnmObj(NULL, pAccessor, "ABPress_00_in_00.brlan");
        mRoots[i].pAnmOut =
            mpLayout->createAnmObj(NULL, pAccessor, "ABPress_00_out_00.brlan");
    }

    mRoots[ERoot_Bg].pPane = mpLayout->findPane("N_bg_00");
    mRoots[ERoot_Main].pPane = mpLayout->findPane("N_main_00");

    for (int i = 0; i < PLAYER_MAX; i++) {
        Player* pPlayer = &mPlayers[i];
        char name[256];

        std::sprintf(name, "N_player_%02d", i);
        pPlayer->pPane = mpLayout->findPane(name);

        std::sprintf(name, "P_pColor1_%02d", i);
        pPlayer->pColor1 = mpLayout->findPicture(name);
        std::sprintf(name, "P_pColor2_%02d", i);
        pPlayer->pColor2 = mpLayout->findPicture(name);

        std::sprintf(name, "N_LED_%02d", i);
        pPlayer->pLedRootPane = mpLayout->findPane(name);

        for (int j = 0; j < LED_MAX; j++) {
            std::sprintf(name, "P_P%dLED_%02d", j + 1, i);
            pPlayer->pLedPanes[j] = mpLayout->findPane(name);
            pPlayer->pAnmLed[j] = mpLayout->createAnmObj(
                NULL, pAccessor, "ABPress_00_LED_00.brlan");
        }

        std::sprintf(name, "N_ok_%02d", i);
        pPlayer->pOkPane = mpLayout->findPane(name);
        pPlayer->pAnmOkLed = mpLayout->createAnmObj(NULL, pAccessor,
                                                    "ABPress_00_inOK_00.brlan");
        pPlayer->pAnmOk = mpLayout->createAnmObj(NULL, pAccessor,
                                                 "ABPress_00_inOK_00.brlan");

        std::sprintf(name, "T_pName_%02d", i);
        pPlayer->pNameText = mpLayout->findTextBox(name);

        if (!kokeshi) {
            pPlayer->pKokeshi = NULL;
        }

        std::sprintf(name, "T_ok_%02d", i);
        mpLayout->findTextBox(name)->setMessage(mpMessage, 871, 0);
    }

    mpLayout->findTextBox("T_ABPress_00")->setMessage(mpMessage, 880, 0);
}

void RPSportsLytABPress::Reset() {
    mState = EState_None;
    mTimer = -1;
    mpLayout->reset();

    mState = EState_None;
    mpLayout->unbindAllAnmObj();

    mPlayer = 0;
    mIsFinished = false;
}

void RPSportsLytABPress::Calc() {
    if (mState == EState_None) {
        return;
    }

    if (mTimer < 0) {
        mTimer = 0;
    }

    switch (mState) {
    case EState_None: {
        break;
    }

    case EState_Open: {
        mpLayout->reset();
        mpLayout->unbindAllAnmObj();

        for (int i = 0; i < ERoot_Max; i++) {
            RPSysLayout::bindAnmObjToPane(mRoots[i].pAnmIn, mRoots[i].pPane,
                                          true);
            mRoots[i].pAnmIn->play();
        }

        for (int i = 0; i < PLAYER_MAX; i++) {
            Player* pPlayer = &mPlayers[i];

            RPSysLayout::forceBindAnmObjToPane(pPlayer->pAnmOkLed,
                                               pPlayer->pLedRootPane, true);
            RPSysLayout::forceBindAnmObjToPane(pPlayer->pAnmOk,
                                               pPlayer->pOkPane, true);
            pPlayer->pAnmOkLed->play();
            pPlayer->pAnmOk->play();

            for (int j = 0; j < LED_MAX; j++) {
                RPSysLayout::forceBindAnmObjToPane(
                    pPlayer->pAnmLed[j], pPlayer->pLedPanes[j], true);
                pPlayer->pAnmLed[j]->play();
            }

            pPlayer->unk40 = false;
            pPlayer->state = EPlayerState_None;
        }

        mState = EState_In;
        mTimer = -1;
        break;
    }

    case EState_In: {
        if (mRoots[ERoot_Bg].pAnmIn->isFinished()) {
            mState = EState_Wait;
            mTimer = -1;
        }
        break;
    }

    case EState_Close: {
        if (mTimer == CLOSE_WAIT) {
            for (int i = 0; i < ERoot_Max; i++) {
                RPSysLayout::unbindAnmObjToPane(mRoots[i].pAnmIn,
                                                mRoots[i].pPane, true);
                RPSysLayout::unbindAnmObjToPane(mRoots[i].pAnmOut,
                                                mRoots[i].pPane, true);
                RPSysLayout::bindAnmObjToPane(mRoots[i].pAnmOut,
                                              mRoots[i].pPane, true);

                for (int j = 0; j < PLAYER_MAX; j++) {
                    RPSysLayout::unbindAnmObjToPane(
                        mRoots[i].pAnmOut, mPlayers[j].pLedRootPane, true);
                    RPSysLayout::unbindAnmObjToPane(
                        mRoots[i].pAnmOut, mPlayers[j].pOkPane, true);
                }

                if (mPlayer != PLAYER_ALL) {
                    mRoots[i].pAnmOut->play();
                }
            }
        }

        if (mTimer > CLOSE_WAIT) {
            if (mPlayer == PLAYER_ALL) {
                mIsFinished = true;
            } else if (mRoots[ERoot_Bg].pAnmOut->isFinished()) {
                mState = EState_None;
                mTimer = -1;
                mIsFinished = true;
            }
        }
        break;
    }
    }

    mTimer++;

    bool isAllPress = true;

    for (int i = 0; i < PLAYER_MAX; i++) {
        s32 player = mPlayer == PLAYER_ALL ? i : mPlayer;
        Player* pPlayer = &mPlayers[i];

        // Only the first row is used for a single player
        if (i >= RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum() ||
            (i != 0 && mPlayer >= 0)) {
            pPlayer->pPane->SetVisible(false);
            continue;
        }

        pPlayer->pPane->SetVisible(true);

        int chan = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player);
        s32 led = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                      ->getNthController(chan)
                      ->getChannelID();

        pPlayer->pColor1->applyPlayerColor(player);
        pPlayer->pColor2->applyPlayerColor(player);

        for (int j = 0; j < LED_MAX; j++) {
            pPlayer->pAnmLed[j]->setFrame(led);
        }

        if (pPlayer->state == EPlayerState_None) {
            pPlayer->state = EPlayerState_Wait;
        }

        if (mState == EState_Wait && pPlayer->state != EPlayerState_Press) {
            if (EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                    ->getNthController(chan)
                    ->down(EGG::cCORE_BUTTON_A) &&
                EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                    ->getNthController(chan)
                    ->down(EGG::cCORE_BUTTON_B)) {
                pPlayer->state = EPlayerState_Press;

                const u32 flags[] = {1 << 0, 1 << 1, 1 << 2, 1 << 3};

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("SE_TR_COMMON_Push_AB_CTSP",
                                              flags[chan]);
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("SE_TR_COMMON_Push_AB_TVSP",
                                              flags[chan]);
            }
        }

        if (pPlayer->state != EPlayerState_Press) {
            isAllPress = false;
        }

        if (pPlayer->state != EPlayerState_Press) {
            pPlayer->pOkPane->SetVisible(false);
            pPlayer->pAnmOkLed->setRate(0.0f);
            pPlayer->pAnmOk->setRate(0.0f);
        } else {
            pPlayer->pOkPane->SetVisible(true);
            pPlayer->pAnmOkLed->setRate(1.0f);
            pPlayer->pAnmOk->setRate(1.0f);
        }

        pPlayer->pNameText->setMessage(
            mpMessage, 870, 0, 1,
            mPlayers[player].pKokeshi->GetAdditionalInfo().name);
    }

    if (mState == EState_Wait && isAllPress) {
        mState = EState_Close;
        mTimer = -1;

        if (mPlayer == PLAYER_ALL) {
            for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
                 i++) {
                RP_GET_INSTANCE(RPSysPlayerMgr)->setABPress(i);
            }
        } else {
            RP_GET_INSTANCE(RPSysPlayerMgr)->setABPress(mPlayer);
        }
    }

    if (mState != EState_None) {
        mpLayout->calc();
    }
}

void RPSportsLytABPress::Draw() {
    if (mState != EState_None) {
        mpLayout->draw();
    }
}

void RPSportsLytABPress::Open(s32 player) {
    if (!IsNeeded(player)) {
        mIsFinished = true;
    } else {
        mState = EState_Open;
        mTimer = -1;
        mPlayer = player;
        mIsFinished = false;
    }
}

bool RPSportsLytABPress::IsNeeded(s32 player) const {
    bool isPress = true;

    if (player == PLAYER_ALL) {
        for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
             i++) {
            if (!RP_GET_INSTANCE(RPSysPlayerMgr)->isABPress(i)) {
                isPress = false;
            }
        }
    } else if (!RP_GET_INSTANCE(RPSysPlayerMgr)->isABPress(player)) {
        isPress = false;
    }

    return !isPress;
}

bool RPSportsLytABPress::IsFinished() const {
    return mIsFinished;
}
