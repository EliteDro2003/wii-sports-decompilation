#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTitle.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <nw4r/lyt.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

// TODO: Use RPSportsPackTitleScene once that class has its real layout.
struct TitleScene {
    char unk0[0x88];
    RPSysMessage* pMessage; // at 0x88
};
extern "C" TitleScene* lbl_804BF718;

RPSportsLytTitle::~RPSportsLytTitle() {}

RPSportsLytTitle::RPSportsLytTitle() {
    mpLogo = new RPSportsLytTitleLogo;
    mpPush = new RPSportsLytTitlePush;
}

void RPSportsLytTitle::LoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPUtlGameResourceMgr::instance()->GetFile(
        "SpTitle.arc", RPUtlGameResourceMgr::EArchive_GameLocal));

    mpLogo->LoadResource(pAccessor);
    mpPush->LoadResource(pAccessor);
}

void RPSportsLytTitle::Reset() {
    mpLogo->Reset();
    mpPush->Reset();
}

void RPSportsLytTitle::Calc() {
    mpLogo->Calc();
    mpPush->Calc();
}

void RPSportsLytTitle::Draw() {
    mpLogo->Draw();
    mpPush->Draw();
}

void RPSportsLytTitle::StartLogo() {
    mpLogo->Start();
}

void RPSportsLytTitle::StartPush() {
    mpPush->Start();
}

void RPSportsLytTitleLogo::LoadResource(RPSysLytResAccessor* pAccessor) {
    int i;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "SpTitle_01.brlyt");

    const char* paneNames[EPane_Max] = {"N_titleRoot_00", "P_titleENG_00",
                                        "P_titleJPN_00"};
    i = EPane_Max - 1;
    do {
        mpPane[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* anmNames[EAnm_Max] = {"SpTitle_01_in_00.brlan"};
    i = EAnm_Max - 1;
    do {
        mpAnm[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    mpPane[EPane_Root]->SetVisible(true);

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_J) {
        mpPane[EPane_TitleJPN]->SetVisible(true);
        mpPane[EPane_TitleENG]->SetVisible(false);
    } else {
        mpPane[EPane_TitleJPN]->SetVisible(false);
        mpPane[EPane_TitleENG]->SetVisible(true);
    }
}

void RPSportsLytTitlePush::LoadResource(RPSysLytResAccessor* pAccessor) {
    int i;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "SpTitle_00.brlyt");

    const char* paneNames[EPane_Max] = {"T_titleRoot_00", "N_pushAB_00",
                                        "N_AButton_00",   "N_BButton_00",
                                        "N_lineA_00",     "N_lineB_00"};
    i = EPane_Max - 1;
    do {
        mpPane[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* anmNames[EAnm_Max] = {
        "SpTitle_00_in_00.brlan",     "SpTitle_00_upDown_00.brlan",
        "SpTitle_00_upDown_00.brlan", "SpTitle_00_upDown_00.brlan",
        "SpTitle_00_push_00.brlan",   "SpTitle_00_push_00.brlan",
        "SpTitle_00_push_00.brlan"};
    i = EAnm_Max - 1;
    do {
        mpAnm[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* textBoxNames[ETextBox_Max] = {"T_pushAB_00"};
    i = ETextBox_Max - 1;
    do {
        mpTextBox[i] = mpLayout->findTextBox(textBoxNames[i]);
    } while (--i >= 0);

    mpTextBox[ETextBox_PushAB]->setMessage(lbl_804BF718->pMessage, 0x74EA, 0,
                                           0);
}

void RPSportsLytTitlePush::Calc() {
    switch (mState) {
    case EState_Hide: {
        mpLayout->unbindAllAnmObj();
        RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_In], mpPane[EPane_Text]);
        mpAnm[EAnm_In]->setFrame(0.0f);
        mpAnm[EAnm_In]->setRate(0.0f);
        break;
    }

    case EState_In: {
        if (mpAnm[EAnm_In]->isFinished()) {
            mState = EState_Wait;

            mpLayout->unbindAllAnmObj();
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_RootUp],
                                          mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AUp],
                                          mpPane[EPane_AButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AUp],
                                          mpPane[EPane_LineA]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BUp],
                                          mpPane[EPane_BButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BUp],
                                          mpPane[EPane_LineB]);

            mpAnm[EAnm_RootUp]->play();
            mpAnm[EAnm_AUp]->play();
            mpAnm[EAnm_BUp]->play();

            mPrevHoldA = mHoldA;
            mPrevHoldB = mHoldB;
        }
        break;
    }

    case EState_Wait: {
        BOOL trigA = mHoldA && !mPrevHoldA;
        BOOL releaseA = !mHoldA && mPrevHoldA;
        BOOL trigB = mHoldB && !mPrevHoldB;
        BOOL releaseB = !mHoldB && mPrevHoldB;
        if (trigA) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AUp],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AUp],
                                            mpPane[EPane_LineA]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_LineA]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_APush],
                                          mpPane[EPane_AButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_APush],
                                          mpPane[EPane_LineA]);
            mpAnm[EAnm_APush]->play();

            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootUp],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_RootPush],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_RootPush]->play();
            mpAnm[EAnm_RootPush]->setRate(1.0f);
        } else if (releaseA) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AUp],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AUp],
                                            mpPane[EPane_LineA]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_LineA]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AUp],
                                          mpPane[EPane_AButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AUp],
                                          mpPane[EPane_LineA]);
            mpAnm[EAnm_AUp]->play();
        }

        if (trigB) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BUp],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BUp],
                                            mpPane[EPane_LineB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_LineB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BPush],
                                          mpPane[EPane_BButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BPush],
                                          mpPane[EPane_LineB]);
            mpAnm[EAnm_BPush]->play();

            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootUp],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_RootPush],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_RootPush]->play();
            mpAnm[EAnm_RootPush]->setRate(1.0f);
        } else if (releaseB) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BUp],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BUp],
                                            mpPane[EPane_LineB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_LineB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BUp],
                                          mpPane[EPane_BButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BUp],
                                          mpPane[EPane_LineB]);
            mpAnm[EAnm_BUp]->play();
        }

        if (mpAnm[EAnm_RootPush]->isFinished()) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_RootUp],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_RootUp],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_RootUp]->play();

            mpAnm[EAnm_RootPush]->setFrame(0.0f);
            mpAnm[EAnm_RootPush]->setRate(0.0f);
        }

        if ((mHoldA && trigB) || (trigA && mHoldB)) {
            mState = EState_End;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_KEY_AB_01_TVSP", 0xF);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_KEY_AB_01_CTSP", 1);
        } else if (trigA && !mHoldB) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_AB_pri_A_01");
        } else if (trigB && !mHoldA) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_AB_pri_B_01");
        }

        mPrevHoldA = mHoldA;
        mPrevHoldB = mHoldB;
        break;
    }
    }

    mpLayout->calc();
}

// Not in the final game (stripped by the linker), but needed to place 0.0f
// after the other constants in .sdata2. The name and body are guesses.
void RPSportsLytTitleStripped(RPSysLytAnmObj* pAnm) {
    pAnm->play();
    pAnm->setRate(1.0f);
}
