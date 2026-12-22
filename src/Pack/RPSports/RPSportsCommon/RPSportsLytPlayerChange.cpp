#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerChange.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" void* lbl_804BF740;

extern "C" s32 fn_801F93C4(void* pMgr, s32 player);
extern "C" s32 fn_801F9404(void* pMgr);
extern "C" s32 fn_801F9410(void* pMgr);
extern "C" void* fn_801F9390(void* pMgr, s32 player);
extern "C" s32 fn_801F8534(void* pRecord);
extern "C" s32 fn_801F84C0(void* pRecord);

extern const u8 lbl_80383990[24];
const u8 lbl_80383990[24] = {0, 2, 1, 4, 2, 3, 3, 1, 4, 4, 5, 2,
                             6, 1, 7, 3, 0, 5, 1, 5, 2, 5, 3, 5};

s32 lbl_804BF6E8;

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

void RPSportsLytPlayerChange::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();

    mState = 0;
    mLedStates[3] = -1;
    mLedStates[2] = -1;
    mLedStates[1] = -1;
    mLedStates[0] = -1;

    RPSportsBaseScene::GetInstance()->GetSkipAButton()->Reset();

    mIsAuto = false;
    mWaitTimer = 0;
    mIsSePlayed = false;
}

static inline void ShowButton(RPSysLayout* pLayout) {
    RPSportsSkipAButton* p = RPSportsBaseScene::GetInstance()->GetSkipAButton();
    p->Open(pLayout->findPane("N_ABuPosition_00"), 1, 0.0f, 0.0f);
}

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

void RPSportsLytPlayerChange::Calc(const RPSportsLayoutArg* pArg) {
    if ((mState == 1 || mState == 2) && !mIsSePlayed) {
        if (lbl_804BF6E8 == 1 || pArg->timer > 30) {
            u32 playerFlag = 0;
            s32 remote = fn_801F93C4(lbl_804BF740, pArg->player);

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

    switch (mState) {
    case 0: {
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

        mState = 1;
        mpBasePicture->applyPlayerColor(pArg->player);

        if (lbl_804BF6E8 == 1 && fn_801F9410(lbl_804BF740) == 1) {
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

    case 1: {
        if (mpAnmIn->isFinished()) {
            mState = 2;
            RPSportsBaseScene::GetInstance()->GetLytABPress()->Open(
                pArg->player);
        }
        break;
    }

    case 2: {
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->ClearPlayers();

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
        if (mIsAuto && mWaitTimer > 102) {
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

            mState = 3;
        }
        break;
    }

    case 3: {
        if (mpAnmOut->isFinished() &&
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsClosed()) {
            mState = 0;
        }
        break;
    }
    }

    for (int i = 0; i < LED_MAX; i++) {
        int on = 0;
        s32 remote = fn_801F93C4(lbl_804BF740, pArg->player);
        if (i == EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                     ->getNthController(remote)
                     ->getChannelID()) {
            on = 1;
        }

        UpdateLed(mpLedAnms, mpLedPanes, mLedStates, i, on);
    }

    void* pSaveMgr = lbl_804BF740;
    bool visible = false;
    s32 num = fn_801F9410(pSaveMgr);
    if (fn_801F9404(pSaveMgr) < num) {
        visible = true;
    }
    mpStrapPane->SetVisible(visible);

    void* pRecord = fn_801F9390(lbl_804BF740, pArg->player);
    fn_801F8534(pRecord);
    mpNameText->setMessage(mpMessage, 0x5A51, 0, 2, fn_801F8534(pRecord),
                           fn_801F84C0(pRecord));

    mpLayout->calc();
}

void RPSportsLytPlayerChange::Draw() {
    mpLayout->draw();
}

bool RPSportsLytPlayerChange::IsClosed() {
    return mState == 0;
}
