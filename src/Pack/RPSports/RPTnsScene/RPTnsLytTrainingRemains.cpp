#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>

#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

// TODO: use RPTnsMain.h
struct RPTnsMainView {
    u8 unk0[0x34];
    RPSysMessage* mpMessage; // at 0x34

    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
};
extern "C" RPTnsMainView* lbl_804BF768;

// TODO: use RPTnsConfig.h
struct RPTnsConfigView {
    u8 unk0[0x8];
    s32 mGameMode; // at 0x8
};
extern "C" RPTnsConfigView* lbl_804BF770;

RPTnsLytTrainingRemains::~RPTnsLytTrainingRemains() {}

RPTnsLytTrainingRemains::RPTnsLytTrainingRemains() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytTrainingRemains::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "training_01.brlyt");

    const char* const anmNames[EAnm_Max] = {"training_01_blink_00.brlan",
                                            "training_01_in_00.brlan",
                                            "training_01_in_01.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_remains_00", "T_remains_03"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {"T_remains_00", "T_remains_01",
                                              "T_remains_02", "T_remains_03"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    RPSysMessage* pMessage = lbl_804BF768->GetMessage();
    switch (lbl_804BF770->mGameMode) {
    case 1:
    case 2: {
        mpTexts[EText_Label0]->setMessage(pMessage, 0x5410, 0);
        mpTexts[EText_Label1]->setMessage(pMessage, 0x5410, 0);
        break;
    }

    case 3: {
        mpTexts[EText_Label0]->setMessage(pMessage, 0x5406, 0);
        mpTexts[EText_Label1]->setMessage(pMessage, 0x5406, 0);
        break;
    }
    }
}

/**
 * @brief Hides the layout and clears the counter
 */
void RPTnsLytTrainingRemains::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);

    mRemains = -1;
    SetRemains(0);
    mpAnms[EAnm_Blink]->play();
}

/**
 * @brief Updates the in/out animation and the number text
 */
void RPTnsLytTrainingRemains::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);
        } else if (mpLayout->isFinishedDynAnmIn()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpLayout->startDynAnmOut(0);
        } else if (mpLayout->isFinishedDynAnmOut()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    RPSysStringUtility::GetStringHalfSizeNumber(mRemains, mRemainsStr,
                                                REMAINS_STR_MAX, false);
    mpTexts[EText_Number0]->setText(mRemainsStr);
    mpTexts[EText_Number1]->setText(mRemainsStr);

    mpLayout->calc();
}

void RPTnsLytTrainingRemains::OnDraw() {
    if (!IsClosed()) {
        mpLayout->draw();
    }
}

void RPTnsLytTrainingRemains::Show() {
    mFlags |= EFlag_Show;
}

void RPTnsLytTrainingRemains::Hide() {
    mFlags &= ~EFlag_Show;
}

void RPTnsLytTrainingRemains::SetRemains(s32 remains) {
    if (mRemains != remains) {
        StartAnm(EAnm_In0, EPane_Remains);
    }

    mRemains = remains;
}
