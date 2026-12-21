#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerIntroLyt.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

struct UnkSceneObj {
    u8 _00[0x7C];
    void* p7C; // at 0x7C
    u8 _80[0x98 - 0x80];
    void* p98; // at 0x98
};

extern "C" UnkSceneObj* lbl_804BF730;
extern "C" void* lbl_804BF740;

extern "C" s32 fn_801F93C4(void* pMgr, s32 player);
extern "C" s32 fn_801F9404(void* pMgr);
extern "C" s32 fn_801F9410(void* pMgr);
extern "C" void* fn_801F9390(void* pMgr, s32 player);
extern "C" s32 fn_801F8534(void* pRecord);
extern "C" s32 fn_801F84C0(void* pRecord);
extern "C" void fn_801FF9D0(void* p, nw4r::lyt::Pane* pPane, int x, f32 a,
                            f32 b);
extern "C" void fn_801FF988(void* p);
extern "C" void fn_801FF94C(void* p, int x);
extern "C" void fn_801FF958(void* p, s32 player);
extern "C" s32 fn_801FF9B0(void* p);
extern "C" s32 fn_801FF9A0(void* p);
extern "C" void fn_801FFC74(void* p);
extern "C" s32 fn_801D1948(void* p);
extern "C" void fn_801D19DC(void* p, s32 player);
extern "C" void fn_801EE518(UnkSceneObj* p, int x);

extern const u8 lbl_80383990[24];
const u8 lbl_80383990[24] = {0, 2, 1, 4, 2, 3, 3, 1, 4, 4, 5, 2,
                             6, 1, 7, 3, 0, 5, 1, 5, 2, 5, 3, 5};

s32 lbl_804BF6E8;

void RPSportsPlayerIntroLyt::Init(RPSysLytResAccessor* pAccessor,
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

void RPSportsPlayerIntroLyt::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();

    mState = 0;
    mLedStates[3] = -1;
    mLedStates[2] = -1;
    mLedStates[1] = -1;
    mLedStates[0] = -1;

    fn_801FFC74(lbl_804BF730->p7C);

    mIsAuto = false;
    mWaitTimer = 0;
    mIsSePlayed = false;
}

inline void RPSportsPlayerIntroLyt::CalcLed(const RPSportsLayoutArg* pArg,
                                            int i) {
    int on = 0;
    s32 remote = fn_801F93C4(lbl_804BF740, pArg->player);

    if (i == EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                 ->getNthController(remote)
                 ->getChannelID()) {
        on = 1;
    }

    if (on != mLedStates[i]) {
        if (mLedStates[i] >= 0) {
            RPSysLayout::unbindAnmObjToPane(mpLedAnms[i][mLedStates[i]],
                                            mpLedPanes[i], true);
        }

        RPSysLayout::bindAnmObjToPane(mpLedAnms[i][on], mpLedPanes[i],
                                      true);

        RPSysLytAnmObj* pAnm = mpLedAnms[i][on];
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mLedStates[i] = on;
    }
}

inline void RPSportsPlayerIntroLyt::CalcLeds(const RPSportsLayoutArg* pArg) {
    for (int i = 0; i < LED_MAX; i++) {
        CalcLed(pArg, i);
    }
}

void RPSportsPlayerIntroLyt::Calc(const RPSportsLayoutArg* pArg) {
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
            void* p = lbl_804BF730->p7C;
            fn_801FF9D0(p, mpLayout->findPane("N_ABuPosition_00"), 1, 0.0f,
                        0.0f);
        }
        break;
    }

    case 1: {
        if (mpAnmIn->isFinished()) {
            mState = 2;
            fn_801D19DC(lbl_804BF730->p98, pArg->player);
        }
        break;
    }

    case 2: {
        fn_801FF988(lbl_804BF730->p7C);

        if (!fn_801D1948(lbl_804BF730->p98)) {
            fn_801FF94C(lbl_804BF730->p7C, 0);
            fn_801EE518(lbl_804BF730, 0);
            break;
        }

        mWaitTimer++;
        fn_801FF94C(lbl_804BF730->p7C, 1);
        fn_801EE518(lbl_804BF730, 1);
        fn_801FF958(lbl_804BF730->p7C, pArg->player);

        bool next = false;
        if (!mIsAuto && fn_801FF9B0(lbl_804BF730->p7C)) {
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
        if (mpAnmOut->isFinished() && fn_801FF9A0(lbl_804BF730->p7C)) {
            mState = 0;
        }
        break;
    }
    }

    CalcLeds(pArg);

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

void RPSportsPlayerIntroLyt::Draw() {
    mpLayout->draw();
}

bool RPSportsPlayerIntroLyt::IsClosed() {
    return mState == 0;
}

RPUtlLytButtonFrameTable::RPUtlLytButtonFrameTable() {
    for (int i = 0; i < 8; i++) {
        mEntries[i].mIsSet = false;
        mEntries[i].mFrame = 0;
    }
}

void RPUtlLytButtonFrameTable::Set(int idx, s32 frame) {
    mEntries[idx].mIsSet = true;
    mEntries[idx].mFrame = frame;
}

bool RPUtlLytButtonFrameTable::IsSet(int idx) const {
    return mEntries[idx].mIsSet;
}

s32 RPUtlLytButtonFrameTable::Get(int idx) const {
    if (mEntries[idx].mIsSet) {
        return mEntries[idx].mFrame;
    }

    return -1;
}
