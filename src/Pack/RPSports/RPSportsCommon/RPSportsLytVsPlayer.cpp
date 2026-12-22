#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytVsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Current Sports Pack scene (RPSportsBaseScene.cpp)
 * @details Only the fields this unit reads are known.
 */
struct UnkSceneObj {
    RPSysMessage* GetMessage() {
        return pMessage;
    }

    u8 _00[0x54];
    s32 unk54; // at 0x54
    u8 _58[0x60 - 0x58];
    RPSysMessage* pMessage; // at 0x60
    u8 _64[0x7C - 0x64];
    RPSportsSkipAButton* pButtonA; // at 0x7C
    u8 _80[0x90 - 0x80];
    RPSportsCpuData* pCpuData; // at 0x90
};

extern "C" UnkSceneObj* lbl_804BF730;

// TODO: These belong to RPSportsPlayer and RPSportsPlayerMgr. Use the real
// members once those units are written.
class RPSportsPlayer;
class RPSportsPlayerMgr;
extern "C" RPSportsPlayerMgr* lbl_804BF740;
extern "C" f32 fn_801F8360(RPSportsPlayer* pPlayer, int back);
extern "C" const wchar_t* fn_801F84C0(RPSportsPlayer* pPlayer);
extern "C" const wchar_t* fn_801F8534(RPSportsPlayer* pPlayer);
extern "C" const wchar_t* fn_801F938C(RPSportsPlayerMgr* pMgr, f32 skill);
extern "C" RPSportsPlayer* fn_801F9390(RPSportsPlayerMgr* pMgr, int idx);
extern "C" s32 fn_801F93C4(RPSportsPlayerMgr* pMgr, int idx);
extern "C" s32 fn_801F9410(RPSportsPlayerMgr* pMgr);

/**
 * @brief Constructor
 */
RPSportsLytVsPlayer::RPSportsLytVsPlayer() {
    mpMessage = NULL;
    mpLayout = NULL;
    mState = EState_Closed;
    mCpu = -1;
    mEndTime = 0.0f;
    mIsDraw = false;

    for (int i = 0; i < EPane_Max; i++) {
        mpPanes[i] = NULL;
    }
}

/**
 * @brief Loads the layout from spVsPlayer.arc
 *
 * @param pArchive Archive holding spVsPlayer.arc
 * @param pMessage Message resource
 */
void RPSportsLytVsPlayer::Init(EGG::Archive* pArchive, RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create();
    void* pBinary =
        RPSysResourceManager::GetFileFromArchive(pArchive, "spVsPlayer.arc");
    pAccessor->mountArchive(pBinary);

    mpLayout = RPSysLayout::create(NULL, pAccessor, "spVsPlayer_00.brlyt");

    mpAnmIn =
        mpLayout->createAnmObj(NULL, pAccessor, "spVsPlayer_00_in_00.brlan");
    mpAnmOn =
        mpLayout->createAnmObj(NULL, pAccessor, "spVsPlayer_00_on_00.brlan");
    mpAnmOff =
        mpLayout->createAnmObj(NULL, pAccessor, "spVsPlayer_00_off_00.brlan");
    mpAnmP2 =
        mpLayout->createAnmObj(NULL, pAccessor, "spVsPlayer_00_p2_00.brlan");
    mpAnmCpu =
        mpLayout->createAnmObj(NULL, pAccessor, "spVsPlayer_00_cpu_00.brlan");

    mpPanes[EPane_LampL] = mpLayout->findPane("N_lampL_00");
    mpPanes[EPane_LampL0] = mpLayout->findPane("P_lampL_00");
    mpPanes[EPane_LampL1] = mpLayout->findPane("P_lampL_01");
    mpPanes[EPane_LampL2] = mpLayout->findPane("P_lampL_02");
    mpPanes[EPane_LampL3] = mpLayout->findPane("P_lampL_03");
    mpPanes[EPane_LampR] = mpLayout->findPane("N_lampR_00");
    mpPanes[EPane_LampR0] = mpLayout->findPane("P_lampR_00");
    mpPanes[EPane_LampR1] = mpLayout->findPane("P_lampR_01");
    mpPanes[EPane_LampR2] = mpLayout->findPane("P_lampR_02");
    mpPanes[EPane_LampR3] = mpLayout->findPane("P_lampR_03");
    mpPanes[EPane_BaseR0] = mpLayout->findPane("P_baseR_00");
    mpPanes[EPane_BaseR1] = mpLayout->findPane("P_baseR_01");
    mpPanes[EPane_WBaseR] = mpLayout->findPane("P_wbaseR_00");
    mpPanes[EPane_LevelR] = mpLayout->findPane("T_levelR_00");
}

/**
 * @brief Hides the layout
 */
void RPSportsLytVsPlayer::Reset() {
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
    mTimer = 0.0f;
    mIsDraw = false;
    mEndTime = 0.0f;
}

/**
 * @brief Updates the layout
 */
void RPSportsLytVsPlayer::Calc() {
    switch (mState) {
    case EState_Closed: {
        mIsDraw = false;
        break;
    }

    case EState_Open: {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmIn);
        mpAnmIn->play();

        if (fn_801F9410(lbl_804BF740) == 1) {
            RPSysLayout::bindAnmObjToPane(mpAnmCpu, mpPanes[EPane_BaseR0]);
            RPSysLayout::bindAnmObjToPane(mpAnmCpu, mpPanes[EPane_BaseR1]);
            RPSysLayout::bindAnmObjToPane(mpAnmCpu, mpPanes[EPane_WBaseR]);
            RPSysLayout::bindAnmObjToPane(mpAnmCpu, mpPanes[EPane_LevelR]);
        } else {
            RPSysLayout::bindAnmObjToPane(mpAnmP2, mpPanes[EPane_BaseR0]);
            RPSysLayout::bindAnmObjToPane(mpAnmP2, mpPanes[EPane_BaseR1]);
            RPSysLayout::bindAnmObjToPane(mpAnmP2, mpPanes[EPane_WBaseR]);
            RPSysLayout::bindAnmObjToPane(mpAnmP2, mpPanes[EPane_LevelR]);
        }

        int i;
        RPSportsSkipAButton* pButtonA = lbl_804BF730->pButtonA;
        int num = fn_801F9410(lbl_804BF740);
        pButtonA->ClearPlayers();
        for (i = 0; i < num; i++) {
            pButtonA->AddPlayer(i);
        }

        pButtonA->Open(mpLayout->findPane("N_ABuPosition_00"),
                       RPSportsSkipAButton::EMode_One, 0.0f, 0.0f);

        SetName(SetLevel());

        mTimer = 0.0f;
        mState++;
        // FALLTHROUGH
    }

    case EState_Wait: {
        if (fn_801F9410(lbl_804BF740) == 1) {
            SetLamp(0, EPane_LampL, true);
            SetLamp(1, EPane_LampR, false);
        } else {
            SetLamp(0, EPane_LampL, true);
            SetLamp(1, EPane_LampR, true);
        }

        mpLayout->calc();

        if (lbl_804BF730->pButtonA->IsPressed()) {
            mState++;
        }

        mIsDraw = true;
        break;
    }

    case EState_End: {
        if (mEndTime > 0.0f) {
            mEndTime -= 1.0f;
            mpLayout->calc();
            mIsDraw = true;
        } else {
            mIsDraw = false;
        }
        break;
    }
    }
}

/**
 * @brief Draws the layout if it is shown
 */
void RPSportsLytVsPlayer::Draw() {
    if (mIsDraw) {
        mpLayout->draw();
    }
}

/**
 * @brief Opens the layout if it is closed
 */
void RPSportsLytVsPlayer::Open() {
    if (mState == EState_Closed) {
        mState = EState_Open;
    }
}

/**
 * @brief Tests whether a player has pressed the A button
 */
bool RPSportsLytVsPlayer::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Sets the opponent for a one-player game
 *
 * @param cpu Index in RPSportsCpuData (negative for the second player)
 */
void RPSportsLytVsPlayer::SetCpu(int cpu) {
    mCpu = cpu;
}

/**
 * @brief Sets up one player's remote lamps
 *
 * @param player Player index
 * @param pane Pane that holds the player's lamps
 * @param show Whether to show the lamps
 */
void RPSportsLytVsPlayer::SetLamp(int player, int pane, bool show) {
    {    int lamp = pane + 1;
    for (int i = 0; i < LAMP_NUM; i++) {
        RPSysLayout::unbindAnmObjToPane(mpAnmOn, mpPanes[lamp + i]);
        RPSysLayout::unbindAnmObjToPane(mpAnmOff, mpPanes[lamp + i]);
    }

    }
    int lamp = pane + 1;
    if (show) {
        RPSportsPlayerMgr* pMgr = lbl_804BF740;
        // The original looks up the channel twice
        s32 no = fn_801F93C4(pMgr, fn_801F93C4(pMgr, player));
        int channel = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                          ->getNthController(no)
                          ->getChannelID();

        for (int i = 0; i < LAMP_NUM; i++) {
            if (i == channel) {
                RPSysLayout::bindAnmObjToPane(mpAnmOn, mpPanes[lamp + i]);
            } else {
                RPSysLayout::bindAnmObjToPane(mpAnmOff, mpPanes[lamp + i]);
            }
        }
    } else {
        mpPanes[pane]->SetVisible(false);
    }
}

/**
 * @brief Sets the players' names
 *
 * @param skill Skill level of the right player
 */
void RPSportsLytVsPlayer::SetName(f32 skill) {
    RPSportsPlayerMgr* pMgr = lbl_804BF740;
    RPSysMessage* pMessage = lbl_804BF730->GetMessage();
    RPSportsPlayer* pPlayerL = fn_801F9390(pMgr, 0);
    RPSportsPlayer* pPlayerR = fn_801F9390(pMgr, 1);
    int num = fn_801F9410(pMgr);

    mpLayout->findTextBox("T_pNameL_00")
        ->setMessage(pMessage, 0x58B6, 0, 2, fn_801F8534(pPlayerL),
                     fn_801F84C0(pPlayerL));
    mpLayout->findTextBox("T_pNameL_01")
        ->setMessage(pMessage, 0x58B6, 0, 2, fn_801F8534(pPlayerL),
                     fn_801F84C0(pPlayerL));

    if (num == 1) {
        if (mCpu >= 0) {
            const wchar_t* pName =
                lbl_804BF730->pCpuData->GetCpu(mCpu)->GetName();

            mpLayout->findTextBox("T_pNameR_00")
                ->setMessage(pMessage, 0x58C0, 0, 2, pName,
                             fn_801F938C(pMgr, skill));
            mpLayout->findTextBox("T_pNameR_01")
                ->setMessage(pMessage, 0x58C0, 0, 2, pName,
                             fn_801F938C(pMgr, skill));
        } else {
            mpLayout->findTextBox("T_pNameR_00")
                ->setMessage(pMessage, 0x58C0, 0, 2, fn_801F8534(pPlayerR),
                             fn_801F938C(pMgr, skill));
            mpLayout->findTextBox("T_pNameR_01")
                ->setMessage(pMessage, 0x58C0, 0, 2, fn_801F8534(pPlayerR),
                             fn_801F938C(pMgr, skill));
        }
    } else {
        mpLayout->findTextBox("T_pNameR_00")
            ->setMessage(pMessage, 0x58C0, 0, 2, fn_801F8534(pPlayerR),
                         fn_801F84C0(pPlayerR));
        mpLayout->findTextBox("T_pNameR_01")
            ->setMessage(pMessage, 0x58C0, 0, 2, fn_801F8534(pPlayerR),
                         fn_801F84C0(pPlayerR));
    }
}

/**
 * @brief Sets the players' skill levels
 *
 * @return Skill level of the right player
 */
f32 RPSportsLytVsPlayer::SetLevel() {
    static wchar_t sBuffer[32];

    int levelR;
    RPSportsPlayerMgr* pMgr = lbl_804BF740;
    RPSysMessage* pMessage = lbl_804BF730->GetMessage();
    int num = fn_801F9410(pMgr);

    int levelL = fn_801F8360(fn_801F9390(pMgr, 0), 0);
    RPSysStringUtility::GetStringHalfSizeNumber(levelL, sBuffer,
                                                ARRAY_SIZE(sBuffer), false);

    mpLayout->findTextBox("T_levelL_00")
        ->setMessage(pMessage, 0x58B7, 0, 1, sBuffer);
    mpLayout->findTextBox("T_levelL_01")
        ->setMessage(pMessage, 0x58B7, 0, 1, sBuffer);

    if (num == 2) {
        levelR = fn_801F8360(fn_801F9390(pMgr, 1), 0);
    } else {
        // TODO: The original keeps the maximum in r0 and loads the
        // scene field into r3; this gives r4 and r0.
        int max = 1500;
        if (lbl_804BF730->unk54 == 0) {
            max = 1200;
        }

        if (levelL > max) {
            levelL = max;
        }

        int base = levelL + RPUtlMath::RandI(100);
        levelR = base + 50;
    }

    RPSysStringUtility::GetStringHalfSizeNumber(levelR, sBuffer,
                                                ARRAY_SIZE(sBuffer), false);

    mpLayout->findTextBox("T_levelR_00")
        ->setMessage(pMessage, 0x58C1, 0, 1, sBuffer);
    mpLayout->findTextBox("T_levelR_01")
        ->setMessage(pMessage, 0x58C1, 0, 1, sBuffer);

    return levelR;
}
