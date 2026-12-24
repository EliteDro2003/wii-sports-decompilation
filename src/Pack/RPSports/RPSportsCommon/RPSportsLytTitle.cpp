#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTitle.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPackTitleScene/RPSportsPackTitleScene.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <nw4r/lyt.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// MATCH: The functions are written in reverse address order (-inline deferred).

RPSportsLytTitle::~RPSportsLytTitle() {}

RPSportsLytTitle::RPSportsLytTitle() {
    mpLogo = new RPSportsLytTitleLogo;
    mpPush = new RPSportsLytTitlePush;
}

/**
 * @brief Loads both layouts from SpTitle.arc
 */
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

/**
 * @brief Loads the layout and chooses the logo for the region of the console
 *
 * @param pAccessor Layout resource accessor
 */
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

/**
 * @brief Loads the layout and sets the text of the prompt
 *
 * @param pAccessor Layout resource accessor
 */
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

    // "Please press (A) and (B)."
    mpTextBox[ETextBox_PushAB]->setMessage(
        RPSportsPackTitleScene::instance()->GetSportsMessage(), 0x74EA, 0, 0);
}

/**
 * @brief Shows the buttons that are held and waits until both are
 */
void RPSportsLytTitlePush::Calc() {
    switch (mState) {
    case EState_Hide: {
        // The prompt is transparent on the first frame of the animation
        mpLayout->unbindAllAnmObj();
        RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_In], mpPane[EPane_Root]);
        mpAnm[EAnm_In]->setFrame(0.0f);
        mpAnm[EAnm_In]->setRate(0.0f);
        break;
    }

    case EState_In: {
        if (mpAnm[EAnm_In]->isFinished()) {
            mState = EState_Wait;

            // Let the text and the two buttons move up and down
            mpLayout->unbindAllAnmObj();
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_TextIdle],
                                          mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AIdle],
                                          mpPane[EPane_AButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AIdle],
                                          mpPane[EPane_LineA]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BIdle],
                                          mpPane[EPane_BButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BIdle],
                                          mpPane[EPane_LineB]);

            mpAnm[EAnm_TextIdle]->play();
            mpAnm[EAnm_AIdle]->play();
            mpAnm[EAnm_BIdle]->play();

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

        // A button: change its animation, and the one of the text on a press
        if (trigA) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AIdle],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AIdle],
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

            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextIdle],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_TextPush],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_TextPush]->play();
            mpAnm[EAnm_TextPush]->setRate(1.0f);
        } else if (releaseA) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AIdle],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_AIdle],
                                            mpPane[EPane_LineA]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_AButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_APush],
                                            mpPane[EPane_LineA]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AIdle],
                                          mpPane[EPane_AButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_AIdle],
                                          mpPane[EPane_LineA]);
            mpAnm[EAnm_AIdle]->play();
        }

        // B button: the same
        if (trigB) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BIdle],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BIdle],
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

            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextIdle],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_TextPush],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_TextPush]->play();
            mpAnm[EAnm_TextPush]->setRate(1.0f);
        } else if (releaseB) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BIdle],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BIdle],
                                            mpPane[EPane_LineB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_BButton]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_BPush],
                                            mpPane[EPane_LineB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BIdle],
                                          mpPane[EPane_BButton]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_BIdle],
                                          mpPane[EPane_LineB]);
            mpAnm[EAnm_BIdle]->play();
        }

        // Let the text move up and down again. Frame 0 with rate 0 ends the
        // finished state of the push animation
        if (mpAnm[EAnm_TextPush]->isFinished()) {
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextPush],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::unbindAnmObjToPane(mpAnm[EAnm_TextIdle],
                                            mpPane[EPane_PushAB]);
            RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_TextIdle],
                                          mpPane[EPane_PushAB]);
            mpAnm[EAnm_TextIdle]->play();

            mpAnm[EAnm_TextPush]->setFrame(0.0f);
            mpAnm[EAnm_TextPush]->setRate(0.0f);
        }

        // Finish when both buttons are held, or play the sound of a single one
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

// MATCH: Not in the final game (stripped by the linker), but needed to place
// 0.0f after the other constants in .sdata2. The name and body are guesses.
void RPSportsLytTitleStripped(RPSysLytAnmObj* pAnm) {
    pAnm->play();
    pAnm->setRate(1.0f);
}
