#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerTag.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor);

/**
 * @brief Player number select manager (RPSportsPlayerNumSelectMgr.cpp)
 * @details Only the fields this unit reads are known.
 */
struct UnkPlayerSelectMii {
    u8 _00[0x68];
    wchar_t name[1]; // at 0x68
};

struct UnkPlayerSelectInfo {
    int num;                           // at 0x0
    UnkPlayerSelectMii* pMiis[4];      // at 0x4
    s32 controllers[4];                // at 0x14
};

struct UnkPlayerSelectMgr {
    UnkPlayerSelectInfo& GetInfo() {
        return info;
    }

    u8 _00[0x4];
    int mode;                 // at 0x4
    UnkPlayerSelectInfo info; // at 0x8
    u8 _2C[0x74 - 0x2C];
    RPSysMessage* pMessage; // at 0x74
};

extern "C" UnkPlayerSelectMgr* lbl_804BF710;

/**
 * @brief Constructor
 *
 * @param player Player index
 */
RPSportsLytPlayerTag::RPSportsLytPlayerTag(int player) {
    mpStateMachine = new RPSportsStateMachine<RPSportsLytPlayerTag>(this, 2);

    RPSportsStateMachine<RPSportsLytPlayerTag>::StateFunc funcs[2][2] = {
        {NULL, NULL},
        {&RPSportsLytPlayerTag::EnterShown, &RPSportsLytPlayerTag::CalcShown},
    };

    for (int i = 0; i < 2; i++) {
        mpStateMachine->Regist(funcs[i][0], funcs[i][1], i);
    }

    mPlayer = player;
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Layout archive
 */
void RPSportsLytPlayerTag::Load(EGG::Archive* pArchive) {
    fn_801C4034(pArchive, "playerSelect.arc", mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "playerSelect_03.brlyt");

    for (int i = 0; i < 4; i++) {
        mpLampAnm[i] = mpLayout->createAnmObj(
            NULL, mpAccessor, "playerSelect_03_onOffLamp_00.brlan");
    }

    mpNamePane = mpLayout->findPane("N_name_00");
    mp3DPane = mpLayout->findPane("N_3d_00");

    mpLayout->findPicture("P_bg_01")->applyPlayerColor(mPlayer);
    mpLayout->findPicture("P_bgLine_00")->applyPlayerColor(mPlayer);

    int player = mPlayer;
    RPSysMessage* pMessage = lbl_804BF710->pMessage;
    if (player < 2) {
        mpLayout->findTextBox("T_P_00")->setMessage(pMessage, player + 0x276,
                                                   0, 0);
    }
}

/**
 * @brief Hides the tag and stops the lamp animations
 */
void RPSportsLytPlayerTag::Reset() {
    mpStateMachine->Init(EState_Hidden);

    for (int i = 0; i < 4; i++) {
        mpLampAnm[i]->reset();
        mpLampAnm[i]->stop();
        mpLampAnm[i]->setFrame(0.0f);
    }

    mpLayout->unbindAllAnmObj();
    mPos = EGG::Vector2f::zero;
}

/**
 * @brief Updates the state and the layout
 */
void RPSportsLytPlayerTag::Calc() {
    mpStateMachine->Calc();

    if (mpStateMachine->GetState() != EState_Hidden) {
        mpNamePane->SetTranslate(mPos);
        mpLayout->calc();
    }
}

void RPSportsLytPlayerTag::EnterShown() {}

void RPSportsLytPlayerTag::CalcShown() {}

/**
 * @brief Draws the layout
 */
void RPSportsLytPlayerTag::Draw() {
    if (mpStateMachine->GetState() != EState_Hidden) {
        mpLayout->draw();
    }
}

/**
 * @brief Shows (true) or hides (false) the tag
 */
void RPSportsLytPlayerTag::SetShow(bool show) {
    if (!show) {
        mpStateMachine->Change(EState_Hidden);
        return;
    }

    if (mpStateMachine->IsState(EState_Hidden)) {
        const char* lampNames[] = {"P_lamp_00", "P_lamp_01", "P_lamp_02",
                                   "P_lamp_03"};
        UnkPlayerSelectInfo& rInfo = lbl_804BF710->GetInfo();

        for (int i = 0; i < 4; i++) {
            nw4r::lyt::Pane* pPane = mpLayout->findPane(lampNames[i]);
            pPane->UnbindAllAnimation(true);
            RPSysLayout::forceBindAnmObjToPane(mpLampAnm[i], pPane, true);
            mpLampAnm[i]->play();

            if (i == EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                         ->getNthController(rInfo.controllers[mPlayer])
                         ->getChannelID()) {
                mpLampAnm[i]->setRate(1.0f);
            } else {
                mpLampAnm[i]->setRate(0.0f);
            }
        }

        mpLayout->findTextBox("T_name_00")
            ->setMessage(lbl_804BF710->pMessage, 0x280, 0,
                         rInfo.pMiis[mPlayer]->name);

        if (lbl_804BF710->mode == 0) {
            mpLayout->findPane("P_bg_00")->SetVisible(true);
            mpLayout->findPane("N_lamp_00")->SetVisible(true);
            mpLayout->findPane("T_P_00")->SetVisible(false);
        } else {
            mpLayout->findPane("P_bg_00")->SetVisible(false);
            mpLayout->findPane("N_lamp_00")->SetVisible(false);
            mpLayout->findPane("T_P_00")->SetVisible(true);
        }

        mpStateMachine->Change(EState_Shown);
    }
}
