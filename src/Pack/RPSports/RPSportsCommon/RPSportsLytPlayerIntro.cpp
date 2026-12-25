#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMedalScoreData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

namespace {

/**
 * @brief Best record message of a training game
 * @details The message at idx has the singular of the unit ("1 pt"), the next
 * one the plural ("2 pts").
 */
struct RecordMsg {
    RecordMsg(int sport_, int game_, int num_, u32 group_, u32 idx_)
        : sport(sport_), game(game_), num(num_), group(group_), idx(idx_) {}

    int sport; // at 0x0, see RPSysSceneCreator::ESportID
    int game;  // at 0x4, number of the training game
    int num;   // at 0x8, number of score values in the message
    u32 group; // at 0xC
    u32 idx;   // at 0x10
};

} // namespace

//! Length of a score string
static const int SCORE_LEN = 32;
//! Message group of the player's name: "Pro" (or nothing) and the name
static const int MSG_NAME = 29600;

//! Best record messages, ended by the entry with ESportID_Max
static RecordMsg sRecordMsgs[] = {
    RecordMsg(RPSysSceneCreator::ESportID_Tns, 0, 1, 29610, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Tns, 1, 1, 29611, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Tns, 2, 1, 29612, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bsb, 0, 2, 29620, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bsb, 1, 1, 29621, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bsb, 2, 1, 29622, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Gol, 0, 1, 29630, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Gol, 1, 1, 29631, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Gol, 2, 1, 29632, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bow, 0, 1, 29650, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bow, 1, 1, 29652, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Bow, 2, 1, 29651, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Box, 0, 1, 29642, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Box, 1, 1, 29641, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Box, 2, 1, 29640, 0),
    RecordMsg(RPSysSceneCreator::ESportID_Max, 3, 0, 0, 0),
};

//! Score values as text, for the best record message
static wchar_t sScoreText0[SCORE_LEN];
static wchar_t sScoreText1[SCORE_LEN];

//! Number of entries in sRecordMsgs
static int sRecordMsgNum;

//! Platinum medal effects
static const char* sEffectNames[] = {
    "Scm_intro_medal01",
    "Scm_intro_medal02",
    "Scm_intro_medal03",
};

//! The turn sound is played once mTimer is above this (frames)
static f32 sTurnSeFrame = 10.0f;

// The functions are written in reverse address order (-inline deferred).

/**
 * @brief Counts the record messages and creates the platinum medal effects
 */
RPSportsLytPlayerIntro::RPSportsLytPlayerIntro()
    : mpMessage(NULL),
      mpLayout(NULL),
      mState(EState_None),
      mTimer(-1.0f),
      mIsVisible(false),
      mIsSePlayed(false) {
    int num = 0;
    const RecordMsg* pMsg = sRecordMsgs;
    while (true) {
        if (pMsg->sport == RPSysSceneCreator::ESportID_Max) {
            break;
        }
        pMsg++;
        num++;
    }
    sRecordMsgNum = num;

    for (int i = 0; i < EFFECT_MAX; i++) {
        mpEffects[i] = NULL;
        mpEffects[i] = new RPSysEffect(sEffectNames[i], 0, 0);
    }
}

/**
 * @brief Loads the layout, its animations and its panes
 *
 * @param pArchive Archive that holds playerIntroduction.arc
 * @param pMessage Messages of the scene
 */
void RPSportsLytPlayerIntro::Init(EGG::Archive* pArchive,
                                  RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
                                pArchive, "playerIntroduction.arc"),
                            NULL);

    mpLayout =
        RPSysLayout::create(NULL, pAccessor, "playerIntroduction_00.brlyt");

    mpAnms[EAnm_In] = mpLayout->createAnmObj(
        NULL, pAccessor, "playerIntroduction_00_in_00.brlan");
    mpAnms[EAnm_Out] = mpLayout->createAnmObj(
        NULL, pAccessor, "playerIntroduction_00_out_00.brlan");
    mpAnms[EAnm_LedOn] = mpLayout->createAnmObj(
        NULL, pAccessor, "playerIntroduction_00_onLED_00.brlan");
    mpAnms[EAnm_LedOff] = mpLayout->createAnmObj(
        NULL, pAccessor, "playerIntroduction_00_offLED_00.brlan");

    mpPanes[EPane_Led1] = mpLayout->findPane("P_P1LED_00");
    mpPanes[EPane_Led2] = mpLayout->findPane("P_P2LED_00");
    mpPanes[EPane_Led3] = mpLayout->findPane("P_P3LED_00");
    mpPanes[EPane_Led4] = mpLayout->findPane("P_P4LED_00");
    mpPanes[EPane_Medal] = mpLayout->findPane("N_medal_00");
    mpPanes[EPane_MedalCopper] = mpLayout->findPane("P_medalC_00");
    mpPanes[EPane_MedalSilver] = mpLayout->findPane("P_medalS_00");
    mpPanes[EPane_MedalGold] = mpLayout->findPane("P_medalG_00");
    mpPanes[EPane_MedalPlatinum] = mpLayout->findPane("P_medalP_00");
    mpPanes[EPane_Strap] = mpLayout->findPane("N_strap_00");
}

/**
 * @brief Hides the layout and makes it ready to be opened again
 */
void RPSportsLytPlayerIntro::Reset() {
    mpLayout->unbindAllAnmObj();

    mState = EState_None;
    mTimer = -1.0f;
    mIsVisible = false;
    mIsSePlayed = false;

    for (int i = 0; i < EFFECT_MAX; i++) {
        mpEffects[i]->forceKill();
    }
}

/**
 * @brief Runs the introduction from the in animation to the out animation
 */
void RPSportsLytPlayerIntro::Calc() {
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    switch (mState) {
    case EState_None: {
        mIsVisible = false;
        break;
    }

    case EState_Open: {
        StartAnm(EAnm_In);

        OpenButton();
        UpdateColor();
        UpdateName();
        UpdateRecord();
        UpdateMedal();
        UpdateStrap();

        mState = EState_In;
        mTimer = 0.0f;
        // Fallthrough
    }

    case EState_In: {
        UpdateLed();
        mpLayout->calc();

        if (mpAnms[EAnm_In]->isFinished()) {
            int medal = RPSportsPlayerMgr::GetInstance()
                            ->GetPlayer(-1)
                            ->GetTrainingMedal();
            if (medal == RPSportsMedalScoreData::EMedal_Platinum) {
                for (int i = 0; i < EFFECT_MAX; i++) {
                    mpEffects[i]->create();
                }
            }

            RPSportsBaseScene::GetInstance()->GetLytABPress()->Open(player);
            mState = EState_Wait;
        }

        mIsVisible = true;
        break;
    }

    case EState_Wait: {
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->ClearPlayers();
        UpdateLed();
        mpLayout->calc();

        // The A button must not close the introduction, and the pause menu must
        // not open, while the player still has to press A and B
        if (!RPSportsBaseScene::GetInstance()->GetLytABPress()->IsFinished()) {
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->SetVisible(
                false);
            RPSportsBaseScene::GetInstance()->SetPauseEnable(FALSE);
        } else {
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->SetVisible(
                true);
            RPSportsBaseScene::GetInstance()->SetPauseEnable(TRUE);
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->AddPlayer(
                player);

            if (RPSportsBaseScene::GetInstance()
                    ->GetSkipAButton()
                    ->IsPressed()) {
                StartAnm(EAnm_Out);

                for (int i = 0; i < EFFECT_MAX; i++) {
                    mpEffects[i]->forceKill();
                }

                mState = EState_Out;
            }
        }

        mIsVisible = true;
        break;
    }

    case EState_Out: {
        mpLayout->calc();

        if (mpAnms[EAnm_Out]->isFinished()) {
            mState = EState_Close;
        }

        mIsVisible = true;
        break;
    }

    case EState_Close: {
        mIsVisible = false;
        break;
    }
    }

    // Play the turn sound on the player's remote and on the TV
    if (!mIsSePlayed) {
        if (mTimer > sTurnSeFrame) {
            RPSportsBaseScene::GetInstance()->StartTurnSe();
            mIsSePlayed = true;
        }
        if (mTimer >= 0.0f) {
            mTimer += 1.0f;
        }
    }

    UpdateEffect();
}

/**
 * @brief Keeps the platinum medal effects at the medal
 */
void RPSportsLytPlayerIntro::UpdateEffect() {
    if (mpPanes[EPane_Medal] != NULL) {
        const nw4r::math::MTX34& rMtx = mpPanes[EPane_Medal]->GetGlobalMtx();
        nw4r::math::VEC3 pos(rMtx._03, rMtx._13, rMtx._23);

        for (int i = 0; i < EFFECT_MAX; i++) {
            mpEffects[i]->setPos(pos);
            mpEffects[i]->update();
        }
    }
}

/**
 * @brief Draws the layout while the introduction runs
 */
void RPSportsLytPlayerIntro::Draw() {
    if (mIsVisible) {
        mpLayout->draw();
    }
}

/**
 * @brief Starts the introduction of the current player
 * @details Works only once after a Reset.
 */
void RPSportsLytPlayerIntro::Open() {
    if (mState == EState_None) {
        mState = EState_Open;
    }
}

/**
 * @brief Tests whether the out animation has started (or has ended)
 */
bool RPSportsLytPlayerIntro::IsClosing() const {
    return mState >= EState_Out;
}

/**
 * @brief Tests whether the introduction has ended
 */
bool RPSportsLytPlayerIntro::IsClosed() const {
    return mState == EState_Close;
}

void RPSportsLytPlayerIntro::StartAnm(int id) {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[id]);
    mpAnms[id]->play();
}

/**
 * @brief Shows the strap reminder when players share a remote
 */
void RPSportsLytPlayerIntro::UpdateStrap() {
    RPSportsPlayerMgr* pMgr = RPSportsPlayerMgr::GetInstance();
    s32 playerNum = pMgr->GetPlayerNum();

    if (pMgr->GetRemoteNum() < playerNum) {
        mpPanes[EPane_Strap]->SetVisible(true);
    } else {
        mpPanes[EPane_Strap]->SetVisible(false);
    }
}

/**
 * @brief Opens the A button prompt for the current player
 */
void RPSportsLytPlayerIntro::OpenButton() {
    RPSportsSkipAButton* pButton =
        RPSportsBaseScene::GetInstance()->GetSkipAButton();
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    pButton->Reset();
    pButton->ClearPlayers();
    pButton->AddPlayer(player);
    pButton->Open(mpLayout->findPane("N_ABuPosition_00"),
                  RPSportsSkipAButton::EMode_All, 0.0f, 0.0f);
}

void RPSportsLytPlayerIntro::UpdateColor() {
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    mpLayout->findPicture("P_playerColor_00")->applyPlayerColor(player);
}

/**
 * @brief Writes the player's best record in this training game
 * @details Hidden when the player has never played the game.
 */
void RPSportsLytPlayerIntro::UpdateRecord() {
    s32 sport = RPSportsBaseScene::GetInstance()->GetSport();
    s32 game = RPSportsStaticMem::instance()->mGame;
    RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(-1);
    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();

    RPSportsScore score;
    score = pPlayer->GetBestScore();

    RPSysLytTextBox* pText = mpLayout->findTextBox("T_bestRecord_00");

    for (int i = 0; i < sRecordMsgNum; i++) {
        if (sport == sRecordMsgs[i].sport && game == sRecordMsgs[i].game) {
            u32 group = sRecordMsgs[i].group;
            u32 idx = sRecordMsgs[i].idx;
            int num = sRecordMsgs[i].num;

            // GetString tells whether the value takes the singular. The first
            // value decides for the whole message.
            if (!score.GetString(0, sScoreText0, SCORE_LEN, true)) {
                idx++;
            }

            if (num == 1) {
                pText->setMessage(pMessage, group, idx, 1, sScoreText0);
            } else {
                score.GetString(1, sScoreText1, SCORE_LEN, true);
                pText->setMessage(pMessage, group, idx, 2, sScoreText0,
                                  sScoreText1);
            }
        }
    }

    if (pPlayer->GetTrainingPlayCount() == 0) {
        pText->SetVisible(false);
    } else {
        pText->SetVisible(true);
    }
}

void RPSportsLytPlayerIntro::UpdateName() {
    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();
    RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(-1);
    mpLayout->findTextBox("T_pName_00")
        ->setMessage(pMessage, MSG_NAME, 0, 2, pPlayer->GetName(),
                     pPlayer->GetProString());
}

/**
 * @brief Lights the lamp of the current player's remote, and no other
 */
void RPSportsLytPlayerIntro::UpdateLed() {
    RPSportsPlayerMgr* pMgr = RPSportsPlayerMgr::GetInstance();
    s32 chan = pMgr->GetChannel(pMgr->GetCurrentPlayer());
    s32 led = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                  ->getNthController(chan)
                  ->getChannelID();

    for (int i = EPane_Led1; i <= EPane_Led4; i++) {
        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_LedOn], mpPanes[i], true);
        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_LedOff], mpPanes[i], true);
    }

    int no = 0;
    for (int i = EPane_Led1; i <= EPane_Led4; no++, i++) {
        if (no == led) {
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_LedOn], mpPanes[i], true);
        } else {
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_LedOff], mpPanes[i],
                                          true);
        }
    }
}

/**
 * @brief Shows the player's best medal in this training game, if any
 */
void RPSportsLytPlayerIntro::UpdateMedal() {
    RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(-1);
    int medal = pPlayer->GetTrainingMedal();

    if (medal == 0) {
        mpPanes[EPane_Medal]->SetVisible(false);
    } else {
        mpPanes[EPane_Medal]->SetVisible(true);

        for (int i = EPane_MedalCopper, no = 0; i <= EPane_MedalPlatinum;
             i++, no++) {
            // The panes start with bronze, which is medal 1
            if (no == medal - 1) {
                mpPanes[i]->SetVisible(true);
            } else {
                mpPanes[i]->SetVisible(false);
            }
        }
    }
}
