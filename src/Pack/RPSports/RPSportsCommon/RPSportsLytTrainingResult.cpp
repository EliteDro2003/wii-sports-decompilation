#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysLytWindow.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingResult.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_4.h>

#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// The functions are written in reverse address order (-inline deferred).

namespace {

/**
 * @brief Sport IDs of the scene (see RPSportsBaseScene::ESport)
 */
enum ESport {
    ESport_Bsb,
    ESport_Tns,
    ESport_Gol,
    ESport_Box,
    ESport_Bow,
    ESport_None, //!< Table entry for every sport
};

//! Table entry for every training game
const int GAME_NONE = 3;

/**
 * @brief How a text box is filled in
 */
enum ETextKind {
    EKind_End = -1, //!< End of the table

    EKind_Match,  //!< Message, only in the entry's sport and game
    EKind_Always, //!< Message, in every game
    EKind_Name,   //!< Player name, in every game
    EKind_Score,  //!< Score value, in every game
    EKind_Unit,   //!< Unit after the score, only in the entry's sport and game
};

/**
 * @brief Text table entry
 */
struct TextInfo {
    int kind;  // at 0x0
    int text;  // at 0x4, index in sTextNames
    int sport; // at 0x8
    int game;  // at 0xC
    //! Score: number of the value. Unit: 1 for singular, 2 for plural
    int param; // at 0x10
    int group; // at 0x14
    int idx;   // at 0x18

    TextInfo(int _kind, int _text, int _sport, int _game, int _param,
             int _group, int _idx)
        : kind(_kind),
          text(_text),
          sport(_sport),
          game(_game),
          param(_param),
          group(_group),
          idx(_idx) {}
};

/**
 * @brief Medal message
 */
struct MedalInfo {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
    u32 color; // at 0x8, see RPSysLayout::changeFontColor
};

} // namespace

static const char* sAnmNames[] = {
    "trainingResult_00_inoutScene_00.brlan",
    "trainingResult_00_medal_00.brlan",
    "trainingResult_00_inIcon_00.brlan",
    "trainingResult_00_keepIcon_00.brlan",
    "trainingResult_00_tpaMedal_00.brlan",
    "trainingResult_00_activeButton_00.brlan",
    "trainingResult_00_pushButton_00.brlan",
    "trainingResult_00_offOnButton_00.brlan",
};

static const char* sPaneNames[] = {
    "N_scene_00",  "N_button_00", "N_face_00",   "N_medal_00",
    "N_hiScore_00", "P_medal_00", "P_button_00", "P_button_01",
    "N_typeA_00",  "N_typeB_00",  "N_typeC_00",
};

/**
 * @brief Names of the text boxes
 * @details 0: game, 1 and 2: player, 3 and 4: buttons, 5 and 6: "Record!".
 *
 * The others are for the score. Each value has a caption, the number and the
 * unit, in this order. 7 to 9 belong to type A, 10 to 15 to type B and 16 to 24
 * to type C (see EScoreType).
 */
static const char* sTextNames[] = {
    "T_gameTitle_00", "T_name_00",    "T_name_01",    "T_button_00",
    "T_button_01",    "T_hiScore_00", "T_hiScore_01", "T_score_09",
    "T_score_13",     "T_score_18",   "T_score_10",   "T_score_14",
    "T_score_15",     "T_score_11",   "T_score_16",   "T_score_17",
    "T_score_00",     "T_score_03",   "T_score_04",   "T_score_01",
    "T_score_05",     "T_score_06",   "T_score_02",   "T_score_07",
    "T_score_08",
};

//! Medal effects: three for platinum, then two for each other medal
static const char* sEffectNames[] = {
    "Scm_platinum_wait01", "Scm_platinum_wait02", "Scm_platinum_wait03",
    "Scm_gold_wait01",     "Scm_gold_wait02",     "Scm_silver_wait01",
    "Scm_silver_wait02",   "Scm_bronze_wait01",   "Scm_bronze_wait02",
};

//! Text table (kind, text, sport, game, parameter, message group and index)
static TextInfo sTextInfos[] = {
    TextInfo(EKind_Match, 0, ESport_Tns, 0, -1, 0x740E, 0),
    TextInfo(EKind_Match, 0, ESport_Tns, 1, -1, 0x740F, 0),
    TextInfo(EKind_Match, 0, ESport_Tns, 2, -1, 0x7410, 0),
    TextInfo(EKind_Match, 0, ESport_Bsb, 0, -1, 0x7418, 0),
    TextInfo(EKind_Match, 0, ESport_Bsb, 1, -1, 0x7419, 0),
    TextInfo(EKind_Match, 0, ESport_Bsb, 2, -1, 0x741A, 0),
    TextInfo(EKind_Match, 0, ESport_Bow, 0, -1, 0x7436, 0),
    TextInfo(EKind_Match, 0, ESport_Bow, 1, -1, 0x7438, 0),
    TextInfo(EKind_Match, 0, ESport_Bow, 2, -1, 0x7437, 0),
    TextInfo(EKind_Match, 0, ESport_Gol, 0, -1, 0x7422, 0),
    TextInfo(EKind_Match, 0, ESport_Gol, 1, -1, 0x7423, 0),
    TextInfo(EKind_Match, 0, ESport_Gol, 2, -1, 0x7424, 0),
    TextInfo(EKind_Match, 0, ESport_Box, 0, -1, 0x742E, 0),
    TextInfo(EKind_Match, 0, ESport_Box, 1, -1, 0x742D, 0),
    TextInfo(EKind_Match, 0, ESport_Box, 2, -1, 0x742C, 0),
    TextInfo(EKind_Name, 1, ESport_None, GAME_NONE, -1, 0x7404, 0),
    TextInfo(EKind_Name, 2, ESport_None, GAME_NONE, -1, 0x7404, 0),
    TextInfo(EKind_Always, 3, ESport_None, GAME_NONE, -1, 0x7406, 0),
    TextInfo(EKind_Always, 4, ESport_None, GAME_NONE, -1, 0x7407, 0),
    TextInfo(EKind_Match, 7, ESport_Tns, 0, -1, 0x740E, 1),
    TextInfo(EKind_Match, 7, ESport_Tns, 1, -1, 0x740F, 1),
    TextInfo(EKind_Match, 7, ESport_Tns, 2, -1, 0x7410, 1),
    TextInfo(EKind_Match, 7, ESport_Bsb, 1, -1, 0x7419, 1),
    TextInfo(EKind_Match, 7, ESport_Bsb, 2, -1, 0x741A, 1),
    TextInfo(EKind_Match, 7, ESport_Gol, 0, -1, 0x7422, 1),
    TextInfo(EKind_Match, 7, ESport_Gol, 1, -1, 0x7423, 1),
    TextInfo(EKind_Match, 7, ESport_Gol, 2, -1, 0x7424, 1),
    TextInfo(EKind_Match, 7, ESport_Bow, 0, -1, 0x7436, 1),
    TextInfo(EKind_Match, 7, ESport_Bow, 1, -1, 0x7438, 1),
    TextInfo(EKind_Match, 7, ESport_Bow, 2, -1, 0x7437, 1),
    TextInfo(EKind_Match, 7, ESport_Box, 0, -1, 0x742E, 1),
    TextInfo(EKind_Score, 8, ESport_None, GAME_NONE, 0, 0, 0),
    TextInfo(EKind_Unit, 9, ESport_Tns, 0, 1, 0x740E, 2),
    TextInfo(EKind_Unit, 9, ESport_Tns, 0, 2, 0x740E, 3),
    TextInfo(EKind_Unit, 9, ESport_Tns, 1, 1, 0x740F, 2),
    TextInfo(EKind_Unit, 9, ESport_Tns, 1, 2, 0x740F, 3),
    TextInfo(EKind_Unit, 9, ESport_Tns, 2, 1, 0x7410, 2),
    TextInfo(EKind_Unit, 9, ESport_Tns, 2, 2, 0x7410, 3),
    TextInfo(EKind_Unit, 9, ESport_Bsb, 1, 1, 0x7419, 2),
    TextInfo(EKind_Unit, 9, ESport_Bsb, 1, 2, 0x7419, 3),
    TextInfo(EKind_Unit, 9, ESport_Bsb, 2, 1, 0x741A, 2),
    TextInfo(EKind_Unit, 9, ESport_Bsb, 2, 2, 0x741A, 3),
    TextInfo(EKind_Unit, 9, ESport_Gol, 0, 1, 0x7422, 2),
    TextInfo(EKind_Unit, 9, ESport_Gol, 0, 2, 0x7422, 3),
    TextInfo(EKind_Unit, 9, ESport_Gol, 1, 1, 0x7423, 2),
    TextInfo(EKind_Unit, 9, ESport_Gol, 1, 2, 0x7423, 3),
    TextInfo(EKind_Unit, 9, ESport_Gol, 2, 1, 0x7424, 2),
    TextInfo(EKind_Unit, 9, ESport_Gol, 2, 2, 0x7424, 3),
    TextInfo(EKind_Unit, 9, ESport_Bow, 0, 1, 0x7436, 2),
    TextInfo(EKind_Unit, 9, ESport_Bow, 0, 2, 0x7436, 3),
    TextInfo(EKind_Unit, 9, ESport_Bow, 1, 1, 0x7438, 2),
    TextInfo(EKind_Unit, 9, ESport_Bow, 1, 2, 0x7438, 3),
    TextInfo(EKind_Unit, 9, ESport_Bow, 2, 1, 0x7437, 2),
    TextInfo(EKind_Unit, 9, ESport_Bow, 2, 2, 0x7437, 3),
    TextInfo(EKind_Unit, 9, ESport_Box, 0, 1, 0x742E, 2),
    TextInfo(EKind_Unit, 9, ESport_Box, 0, 2, 0x742E, 3),
    TextInfo(EKind_Match, 10, ESport_Bsb, 0, -1, 0x7418, 1),
    TextInfo(EKind_Score, 11, ESport_Bsb, 0, 0, 0, 0),
    TextInfo(EKind_Unit, 12, ESport_Bsb, 0, 1, 0x7418, 2),
    TextInfo(EKind_Unit, 12, ESport_Bsb, 0, 2, 0x7418, 3),
    TextInfo(EKind_Match, 13, ESport_Bsb, 0, -1, 0x7418, 4),
    TextInfo(EKind_Score, 14, ESport_Bsb, 0, 1, 0, 0),
    TextInfo(EKind_Unit, 15, ESport_Bsb, 0, 1, 0x7418, 5),
    TextInfo(EKind_Unit, 15, ESport_Bsb, 0, 2, 0x7418, 6),
    TextInfo(EKind_Match, 16, ESport_Box, 1, -1, 0x742D, 4),
    TextInfo(EKind_Match, 16, ESport_Box, 2, -1, 0x742C, 4),
    TextInfo(EKind_Match, 19, ESport_Box, 1, -1, 0x742D, 7),
    TextInfo(EKind_Match, 19, ESport_Box, 2, -1, 0x742C, 7),
    TextInfo(EKind_Score, 17, ESport_None, GAME_NONE, 1, 0, 0),
    TextInfo(EKind_Unit, 18, ESport_Box, 1, 1, 0x742D, 5),
    TextInfo(EKind_Unit, 18, ESport_Box, 1, 2, 0x742D, 6),
    TextInfo(EKind_Unit, 18, ESport_Box, 2, 1, 0x742C, 5),
    TextInfo(EKind_Unit, 18, ESport_Box, 2, 2, 0x742C, 6),
    TextInfo(EKind_Score, 20, ESport_None, GAME_NONE, 2, 0, 0),
    TextInfo(EKind_Unit, 21, ESport_Box, 1, 1, 0x742D, 8),
    TextInfo(EKind_Unit, 21, ESport_Box, 1, 2, 0x742D, 9),
    TextInfo(EKind_Unit, 21, ESport_Box, 2, 1, 0x742C, 8),
    TextInfo(EKind_Unit, 21, ESport_Box, 2, 2, 0x742C, 9),
    TextInfo(EKind_Match, 22, ESport_Box, 1, -1, 0x742D, 1),
    TextInfo(EKind_Match, 22, ESport_Box, 2, -1, 0x742C, 1),
    TextInfo(EKind_Score, 23, ESport_None, GAME_NONE, 0, 0, 0),
    TextInfo(EKind_Unit, 24, ESport_Box, 1, 1, 0x742D, 2),
    TextInfo(EKind_Unit, 24, ESport_Box, 1, 2, 0x742D, 3),
    TextInfo(EKind_Unit, 24, ESport_Box, 2, 1, 0x742C, 2),
    TextInfo(EKind_Unit, 24, ESport_Box, 2, 2, 0x742C, 3),
    TextInfo(EKind_End, -1, ESport_None, GAME_NONE, -1, 0, 0),
};

//! Number of the score that is written to a text box
static wchar_t sScoreText[32];

//! Frames to wait before the medal
// MATCH: It comes first in .sbss.
static f32 sMedalWait = 0.0f;

//! Number of entries in the text table, without the end mark
static int sTextInfoNum;

// Frames to wait before each step
static f32 sSkipWait = 60.0f;        //!< Leaving the screen with the A button
static f32 sOutWait = 15.0f;         //!< Sliding the screen out
static f32 sOutEffectWait = 3.0f;    //!< Then, hiding the medal
static f32 sRecordWait = 20.0f;      //!< The "Record!" mark
static f32 sButtonWait = 20.0f;      //!< The buttons or the "A button" prompt
static f32 sMedalEffectWait = 80.0f; //!< The looping effects of the medal

// Medal effect position relative to the medal
static f32 sEffectOfsX = -3.0f;
static f32 sEffectOfsY = 3.0f;

/**
 * @brief Writes a value of the current player's score to a text box
 *
 * @param text Text box (index in sTextNames)
 * @param value Number of the value
 * @return Whether the unit is singular
 */
inline bool RPSportsLytTrainingResult::SetScoreText(int text, int value) {
    RPSportsPlayerMgr* pMgr = RP_GET_INSTANCE(RPSportsPlayerMgr);
    RPSportsScore score;
    score = pMgr->GetBestScore(-1);
    bool singular = score.GetString(value, sScoreText,
                                ARRAY_SIZE(sScoreText), false);
    mpLayout->findTextBox(sTextNames[text])->setText(sScoreText, 0);
    return singular;
}

/**
 * @brief Writes the player's name and the mark of a professional to a text box
 */
inline void RPSportsLytTrainingResult::SetNameText(int text,
                                                   RPSportsPlayer* pPlayer,
                                                   u32 group, u32 idx) {
    RPSysMessage* pMessage;
    const wchar_t* pPro;
    pPro = pPlayer->GetProString();
    const wchar_t* pName = pPlayer->GetName();
    pMessage = RPSportsBaseScene::GetInstance()->GetMessage();
    if (pName != NULL) {
        mpLayout->findTextBox(sTextNames[text])
            ->setMessage(pMessage, group, idx, 2, pName, pPro);
    } else {
        mpLayout->findTextBox(sTextNames[text])
            ->setMessage(pMessage, group, idx, 0);
    }
}

inline void RPSportsLytTrainingResult::KillEffects() {
    for (int i = 0; i < EFFECT_NUM; i++) {
        mpEffects[i]->forceKill();
    }
}

inline void
RPSportsLytTrainingResult::UpdateEffects(const nw4r::math::VEC3& rPos) {
    for (int i = 0; i < EFFECT_NUM; i++) {
        mpEffects[i]->setPos(rPos);
        mpEffects[i]->update();
    }
}

/**
 * @brief Draws the player's Mii icon
 */
inline void RPSportsLytTrainingResult::DrawIcon() {
    RPSportsPlayer* pPlayer = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1);
    GXColor color = {255, 255, 255, mpPanes[Pane_Scene]->GetGlbAlpha()};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 mpPanes[Pane_Face], pPlayer->GetIcon(),
                                 color);
}

inline void RPSportsLytTrainingResult::ChangeState(State& rState) {
    SetNextState(&rState);
}

/**
 * @brief Gets the position for the medal effects
 */
inline nw4r::math::VEC3 RPSportsLytTrainingResult::GetMedalPos() const {
    const nw4r::math::MTX34& rMtx = mpPanes[Pane_Medal]->GetGlobalMtx();
    return nw4r::math::VEC3(rMtx._03 + sEffectOfsX, rMtx._13 + sEffectOfsY,
                            rMtx._23);
}

/**
 * @brief Sets up the states, counts the text table and creates the effects
 */
RPSportsLytTrainingResult::RPSportsLytTrainingResult()
    : mpMessage(NULL),
      mpLayout(NULL),
      mStep(0),
      mScoreType(0),
      mSelect(ESelect_None),
      mMedal(0),
      mIsButton(false),
      mIsVisible(false) {
    mStateStart.Set(this, &RPSportsLytTrainingResult::EnterStart,
                    &RPSportsLytTrainingResult::CalcStart);
    mStateRecord.Set(this, &RPSportsLytTrainingResult::EnterRecord,
                     &RPSportsLytTrainingResult::CalcRecord);
    mStateMedal.Set(this, &RPSportsLytTrainingResult::EnterMedal,
                    &RPSportsLytTrainingResult::CalcMedal);
    mStateWait.Set(this, &RPSportsLytTrainingResult::EnterWait,
                   &RPSportsLytTrainingResult::CalcWait);
    mStateSelect.Set(this, &RPSportsLytTrainingResult::EnterSelect,
                     &RPSportsLytTrainingResult::CalcSelect);
    mStateSkip.Set(this, &RPSportsLytTrainingResult::EnterSkip,
                   &RPSportsLytTrainingResult::CalcSkip);
    mStateOut.Set(this, &RPSportsLytTrainingResult::EnterOut,
                  &RPSportsLytTrainingResult::CalcOut);
    mStateEnd.Set(this, &RPSportsLytTrainingResult::EnterEnd,
                  &RPSportsLytTrainingResult::CalcEnd);
    mStateDecided.Set(this, &RPSportsLytTrainingResult::EnterDecided,
                      &RPSportsLytTrainingResult::CalcDecided);

    int num = 0;
    const TextInfo* pInfo = sTextInfos;
    for (;;) {
        if (pInfo->kind < 0) {
            break;
        }
        pInfo++;
        num++;
    }
    sTextInfoNum = num;

    for (int i = 0; i < EFFECT_NUM; i++) {
        mpEffects[i] = NULL;
        mpEffects[i] = new RPSysEffect(sEffectNames[i], 0, 0);
    }
}

/**
 * @brief Loads the layout and creates the buttons
 *
 * @param pArchive Archive holding trainingResult.arc and the cursor
 * @param pMessage Message data
 */
void RPSportsLytTrainingResult::Load(EGG::Archive* pArchive,
                                     RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive,
                                                 "trainingResult.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, pAccessor, "trainingResult_00.brlyt");

    for (int i = 0; i < Anm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, sAnmNames[i]);
    }

    for (int i = 0; i < Pane_Max; i++) {
        mpPanes[i] = mpLayout->findPane(sPaneNames[i]);
    }

    RPSportsLytButton::Arg arg;
    arg.id = ESelect_Retry;
    arg.pLayout = mpLayout;
    arg.pAccessor = pAccessor;
    arg.pPaneName = "P_button_00";
    arg.pBoundingName = "B_button_00";
    arg.pOnAnmName = "trainingResult_00_activeButton_00.brlan";
    arg.pDecideAnmName = "trainingResult_00_pushButton_00.brlan";
    RPSportsLytButton* pButton0 = new RPSportsLytButton(arg);

    arg.id = ESelect_Quit;
    arg.pPaneName = "P_button_01";
    arg.pBoundingName = "B_button_01";
    RPSportsLytButton* pButton1 = new RPSportsLytButton(arg);

    pButton0->SetNeighbor(RPSportsLytButton::EDirection_Right, pButton1);
    pButton1->SetNeighbor(RPSportsLytButton::EDirection_Left, pButton0);

    AddButton(pButton1);
    AddButton(pButton0);

    RPSportsLayoutCursorBase::Load(pArchive);
}

/**
 * @brief Hides the screen and returns to the initial state
 */
void RPSportsLytTrainingResult::Reset() {
    RPSportsLayoutCursorBase::Reset();
    mpLayout->unbindAllAnmObj();

    mStep = 0;
    mTimer = 0.0f;
    mIsButton = false;
    mIsVisible = false;
    mSelect = ESelect_None;
    RPUtlBaseSequence::Reset();

    int sport = RPSportsBaseScene::GetInstance()->GetSport();
    int game = RPSportsStaticMem::instance()->mUnkC;
    mScoreType = EScoreType_Single;
    switch (sport) {
    case ESport_Bsb:
        if (game == 0) { // Hitting Home Runs
            mScoreType = EScoreType_Homerun;
        }
        break;
    case ESport_Box:
        if (game == 1 || game == 2) { // Dodging, Throwing Punches
            mScoreType = EScoreType_Boxing;
        }
        break;
    }

    KillEffects();
}

/**
 * @brief Updates the sequence, the medal effects and the buttons
 */
void RPSportsLytTrainingResult::Update() {
    static_cast<RPUtlBaseSequence*>(this)->Calc();

    nw4r::math::VEC3 pos = GetMedalPos();
    UpdateEffects(pos);

    if (mIsButton) {
        RPSportsLayoutCursorBase::Calc(
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos(), true);
    }
}

/**
 * @brief Draws the layout, the Mii icon and the cursor
 * @details The layout is drawn twice, so that the "Record!" mark lies over the
 * icon.
 */
void RPSportsLytTrainingResult::Draw() {
    if (!mIsVisible) {
        return;
    }

    mpPanes[Pane_Scene]->SetVisible(true);
    mpPanes[Pane_HiScore]->SetVisible(false);
    mpLayout->draw();

    DrawIcon();
    RPGrpRenderer::BeginDraw2D();

    mpPanes[Pane_Scene]->SetVisible(false);
    mpPanes[Pane_HiScore]->SetVisible(true);
    RPSysLayout::drawInit();
    mpLayout->draw();

    mpPanes[Pane_Scene]->SetVisible(true);
    mpPanes[Pane_HiScore]->SetVisible(true);

    if (mIsButton) {
        RPSportsLayoutCursorBase::Draw();
    }
}

/**
 * @brief Starts showing the result
 */
void RPSportsLytTrainingResult::Start() {
    ChangeState(mStateStart);
}

/**
 * @brief Tests whether the player is done with the screen
 * @details The screen can still be visible, see mStateDecided.
 */
bool RPSportsLytTrainingResult::IsFinished() {
    if (IsCurrentState(&mStateEnd) || IsCurrentState(&mStateDecided)) {
        return true;
    }

    return false;
}

void RPSportsLytTrainingResult::CalcInit() {}

/**
 * @brief Prepares the layout and its texts, and slides the screen in
 */
void RPSportsLytTrainingResult::EnterStart() {
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InOutScene], mpPanes[Pane_Scene]);
    mpAnms[Anm_InOutScene]->setRate(1.0f);
    mpAnms[Anm_InOutScene]->play();

    mpPanes[Pane_Medal]->SetVisible(false);

    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_OffOnButton],
                                  mpPanes[Pane_Button]);
    mpAnms[Anm_OffOnButton]->reset();
    mpAnms[Anm_OffOnButton]->stop();
    mpAnms[Anm_OffOnButton]->setFrame(0.0f);

    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InIcon], mpPanes[Pane_HiScore]);
    mpAnms[Anm_InIcon]->reset();
    mpAnms[Anm_InIcon]->stop();
    mpAnms[Anm_InIcon]->setFrame(0.0f);

    mpPanes[Pane_TypeA]->SetVisible(mScoreType == EScoreType_Single);
    mpPanes[Pane_TypeB]->SetVisible(mScoreType == EScoreType_Homerun);
    mpPanes[Pane_TypeC]->SetVisible(mScoreType == EScoreType_Boxing);

    SetupTexts();

    SetFaceColor();

    mIsVisible = true;
    mSelect = ESelect_None;
}

/**
 * @brief Chooses the first thing to show
 * @details The play count already includes this game. The first game has no
 * older record to beat, so the screen never announces one.
 */
void RPSportsLytTrainingResult::CalcStart() {
    RPSportsPlayer* pPlayer = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1);
    // MATCH: Never used, but the original makes this copy
    RPSysKokeshiGenInfo info = pPlayer->GetIcon()->GetGenInfo();

    if (pPlayer->GetTrainingPlayCount() <= 1) {
        if (pPlayer->mIsNewMedal) {
            ChangeState(mStateMedal);
        } else {
            ChangeState(mStateWait);
        }
    } else if (pPlayer->mIsNewRecord) {
        ChangeState(mStateRecord);
    } else {
        ChangeState(mStateWait);
    }

    mpLayout->calc();
}

/**
 * @brief Writes the "Record!" mark and plays its voice
 * @details If a new medal follows, the voice of the medal plays instead.
 */
void RPSportsLytTrainingResult::EnterRecord() {
    mStep = 0;
    mTimer = 0.0f;

    mpLayout->findTextBox(sTextNames[5])
        ->setMessage(RPSportsBaseScene::GetInstance()->GetMessage(), 0x7405, 0,
                     0);
    mpLayout->findTextBox(sTextNames[6])
        ->setMessage(RPSportsBaseScene::GetInstance()->GetMessage(), 0x7405, 0,
                     0);

    if (!RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1)->mIsNewMedal) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("VOICE_TR_Common_HighScore");
    }
}

/**
 * @brief Shows the "Record!" mark, then goes on to the medal or the buttons
 */
void RPSportsLytTrainingResult::CalcRecord() {
    RPSportsPlayer* pPlayer = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1);

    switch (mStep) {
    // Wait, then let the mark appear
    case 0:
        if (mTimer > sRecordWait) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_MyBestRecord");
            mpAnms[Anm_InIcon]->setRate(1.0f);
            mpAnms[Anm_InIcon]->play();
            mStep++;
        }
        break;
    // Keep the mark on the screen
    case 1:
        if (mpAnms[Anm_InIcon]->isFinished()) {
            RPSysLayout::unbindAnmObjToPane(mpAnms[Anm_InIcon],
                                            mpPanes[Pane_HiScore]);
            RPSysLayout::bindAnmObjToPane(mpAnms[Anm_KeepIcon],
                                          mpPanes[Pane_HiScore]);
            mpAnms[Anm_KeepIcon]->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
            mpAnms[Anm_KeepIcon]->setRate(1.0f);
            mpAnms[Anm_KeepIcon]->play();

            if (pPlayer->mIsNewMedal) {
                ChangeState(mStateMedal);
            } else {
                ChangeState(mStateWait);
            }
        }
        break;
    }

    mTimer += 1.0f;
    mpLayout->calc();
}

/**
 * @brief Prepares the medal picture and message
 */
void RPSportsLytTrainingResult::EnterMedal() {
    mTimer = 0.0f;
    mStep = 0;

    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_TpaMedal],
                                  mpPanes[Pane_MedalPicture]);

    // The player data counts the medals from 1
    int medal = RP_GET_INSTANCE(RPSportsPlayerMgr)
                    ->GetPlayer(-1)
                    ->GetTrainingMedal() -
                1;
    if (medal < EMedal_Bronze) {
        medal = EMedal_Bronze;
    } else if (medal > EMedal_Platinum) {
        medal = EMedal_Platinum;
    }
    mMedal = medal;

    mpAnms[Anm_TpaMedal]->play(static_cast<s16>(medal));
    mpAnms[Anm_TpaMedal]->setRate(0.0f);

    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();
    const MedalInfo infos[EMedal_Max] = {
        {0x74C5, 0, 3}, // Bronze
        {0x74C4, 0, 2}, // Silver
        {0x74C3, 0, 1}, // Gold
        {0x74C2, 0, 0}, // Platinum
    };
    int no = mMedal;
    u32 group = infos[no].group;
    u32 idx = infos[no].idx;

    RPSysLytTextBox* pText = mpLayout->findTextBox("T_medalN_00");
    pText->setMessage(pMessage, group, idx, 0);
    mpLayout->changeFontColor(pText, infos[no].color);
    mpLayout->findTextBox("T_medalN_01")->setMessage(pMessage, group, idx, 0);
}

/**
 * @brief Shows the medal with its sounds and effects
 */
void RPSportsLytTrainingResult::CalcMedal() {
    switch (mStep) {
    // Let the medal appear, with its fanfare and voice
    case 0:
        if (mTimer > sMedalWait) {
            // Not used
            nw4r::math::VEC3 pos = GetMedalPos();

            switch (mMedal) {
            case EMedal_Bronze:
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_Common_Medal_Copper");
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("VOICE_TR_Common_BronzeMedal");
                break;
            case EMedal_Silver:
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_Common_Medal_Silver");
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("VOICE_TR_Common_SilverMedal");
                break;
            case EMedal_Gold:
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_Common_Medal_Gold");
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("VOICE_TR_Common_GoldMedal");
                break;
            case EMedal_Platinum:
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_Common_Medal_Platinum");
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("VOICE_TR_Common_PlatinumMedal");
                break;
            }

            mpPanes[Pane_Medal]->SetVisible(true);
            RPSysLayout::bindAnmObjToPane(mpAnms[Anm_Medal],
                                          mpPanes[Pane_Medal]);
            mpAnms[Anm_Medal]->setRate(1.0f);
            mpAnms[Anm_Medal]->play();

            mTimer = 0.0f;
            mStep++;
        }
        break;
    // One frame later, start the flash
    case 1:
        CreateMedalFlash();
        mStep++;
        break;
    // Later, start the looping effects
    case 2:
        if (mTimer > sMedalEffectWait) {
            switch (mMedal) {
            case EMedal_Bronze:
                mpEffects[7]->create();
                mpEffects[8]->create();
                break;
            case EMedal_Silver:
                mpEffects[5]->create();
                mpEffects[6]->create();
                break;
            case EMedal_Gold:
                mpEffects[3]->create();
                mpEffects[4]->create();
                break;
            case EMedal_Platinum:
                mpEffects[0]->create();
                mpEffects[1]->create();
                mpEffects[2]->create();
                break;
            }
            mStep++;
        }
        break;
    // Wait for the end of the medal animation
    case 3:
        if (mpAnms[Anm_Medal]->isFinished()) {
            ChangeState(mStateWait);
        }
        break;
    }

    mTimer += 1.0f;
    mpLayout->calc();
}

void RPSportsLytTrainingResult::EnterWait() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Waits before showing the buttons or the "A button" prompt
 */
void RPSportsLytTrainingResult::CalcWait() {
    RPSportsPlayerMgr* pMgr = RP_GET_INSTANCE(RPSportsPlayerMgr);
    if (mTimer > sButtonWait) {
        if (pMgr->GetPlayerNum() <= 1) {
            ChangeState(mStateSelect);
        } else {
            ChangeState(mStateSkip);
        }
    }

    mTimer += 1.0f;
    mpLayout->calc();
}

/**
 * @brief Shows the buttons
 */
void RPSportsLytTrainingResult::EnterSelect() {
    mpAnms[Anm_OffOnButton]->setRate(1.0f);
    mpAnms[Anm_OffOnButton]->play();
    mIsButton = true;
}

/**
 * @brief Waits until one of the buttons is pressed
 */
void RPSportsLytTrainingResult::CalcSelect() {
    switch (GetDecidedID()) {
    case ESelect_Retry:
        mSelect = ESelect_Retry;
        break;
    case ESelect_Quit:
        mSelect = ESelect_Quit;
        break;
    }

    if (mSelect != ESelect_None) {
        ChangeState(mStateDecided);
    }

    mpLayout->calc();
}

void RPSportsLytTrainingResult::EnterSkip() {
    mTimer = 0.0f;

    OpenSkipButton();
}

/**
 * @brief Waits for the A button, and at least one second
 * @details A press during that second counts too, once the prompt has appeared.
 * The screen slides out only after the last player. After the others the scene
 * changes to the next player's game.
 */
void RPSportsLytTrainingResult::CalcSkip() {
    RPSportsPlayerMgr* pMgr = RP_GET_INSTANCE(RPSportsPlayerMgr);
    s32 player = pMgr->GetCurrentPlayer();
    s32 num = pMgr->GetPlayerNum();

    if (mTimer > sSkipWait) {
        if (RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            mSelect = ESelect_Skip;
            if (num == 1) {
                ChangeState(mStateDecided);
            } else if (player == num - 1) {
                ChangeState(mStateOut);
            } else {
                ChangeState(mStateDecided);
            }
        }
    } else {
        mTimer += 1.0f;
    }

    mpLayout->calc();
}

void RPSportsLytTrainingResult::EnterOut() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Hides the screen after the last player's result
 */
void RPSportsLytTrainingResult::CalcOut() {
    switch (mStep) {
    // Slide the screen out
    case 0:
        if (mTimer > sOutWait) {
            mpAnms[Anm_InOutScene]->setRate(-1.0f);
            mpAnms[Anm_InOutScene]->playFromEnd();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    // Hide the medal soon after that
    case 1:
        if (mTimer > sOutEffectWait) {
            KillEffects();
            mpPanes[Pane_Medal]->SetVisible(false);
            mStep++;
        }
        break;
    case 2:
        if (mpAnms[Anm_InOutScene]->isFinished()) {
            ChangeState(mStateEnd);
        }
        break;
    }

    mTimer += 1.0f;
    mpLayout->calc();
}

void RPSportsLytTrainingResult::EnterDecided() {}

void RPSportsLytTrainingResult::CalcDecided() {
    mpLayout->calc();
}

void RPSportsLytTrainingResult::EnterEnd() {
    mIsVisible = false;
}

void RPSportsLytTrainingResult::CalcEnd() {}

/**
 * @brief Starts the music that fits the result
 */
void RPSportsLytTrainingResult::PlayBgm() {
    RPSportsPlayer* pPlayer = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1);

    if (pPlayer->mIsNewMedal) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startStreamOnce("STRM_Training_Result03");
    } else if (pPlayer->mIsNewRecord) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startStreamOnce("STRM_Training_Result02");
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startStreamOnce("STRM_Training_Result01");
    }
}

// MATCH: The next two are always inlined, so the linker strips these copies.
// Their place here is a guess from the order of the unit's strings.

/**
 * @brief Shows the "A button" prompt to the current player
 */
void RPSportsLytTrainingResult::OpenSkipButton() {
    RPSportsSkipAButton* pSkipButton =
        RPSportsBaseScene::GetInstance()->GetSkipAButton();
    s32 player = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetCurrentPlayer();
    pSkipButton->Reset();
    pSkipButton->ClearPlayers();
    pSkipButton->AddPlayer(player);
    pSkipButton->Open(mpLayout->findPane("N_AButton_00"),
                      RPSportsSkipAButton::EMode_All, 0.0f, 0.0f);
}

/**
 * @brief Colors the frame around the Mii icon
 */
void RPSportsLytTrainingResult::SetFaceColor() {
    s32 player = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetCurrentPlayer();
    mpLayout->findWindow("W_face_01")->applyPlayerColor(player, true);
}

/**
 * @brief Fills in the text boxes from the text table
 * @details The boxes are filled in by number. A unit has the number after its
 * score, so the last score decides whether it is singular or plural.
 */
void RPSportsLytTrainingResult::SetupTexts() {
    RPSportsBaseScene::ESport sport =
        RPSportsBaseScene::GetInstance()->GetSport();
    int game = RPSportsStaticMem::instance()->mUnkC;
    RPSportsPlayer* pPlayer = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(-1);
    int singular = 0;

    for (int i = 0; i < TEXT_NUM; i++) {
        for (int j = 0; j < sTextInfoNum; j++) {
            const TextInfo& rInfo = sTextInfos[j];
            bool match = sport == rInfo.sport && game == rInfo.game;
            int kind = rInfo.kind;
            int param = rInfo.param;
            int group = rInfo.group;
            int idx = rInfo.idx;

            if (i != rInfo.text) {
                continue;
            }

            switch (kind) {
            case EKind_Match:
                if (match) {
                    mpLayout->findTextBox(sTextNames[i])
                        ->setMessage(
                            RPSportsBaseScene::GetInstance()->GetMessage(),
                            group, idx, 0);
                }
                break;
            case EKind_Always:
                mpLayout->findTextBox(sTextNames[i])
                    ->setMessage(
                        RPSportsBaseScene::GetInstance()->GetMessage(),
                        group, idx, 0);
                break;
            case EKind_Name:
                SetNameText(i, pPlayer, group, idx);
                break;
            case EKind_Score:
                singular = SetScoreText(i, param);
                break;
            case EKind_Unit:
                if (match) {
                    if (singular) {
                        if (param == 1) {
                            mpLayout->findTextBox(sTextNames[i])
                                ->setMessage(
                                    RPSportsBaseScene::GetInstance()
                                        ->GetMessage(),
                                    group, idx, 0);
                        }
                    } else if (param == 2) {
                        mpLayout->findTextBox(sTextNames[i])
                            ->setMessage(
                                RPSportsBaseScene::GetInstance()->GetMessage(),
                                group, idx, 0);
                    }
                }
                break;
            }
        }
    }
}

/**
 * @brief Creates the flash effect of the medal
 */
void RPSportsLytTrainingResult::CreateMedalFlash() {
    nw4r::math::VEC3 pos = GetMedalPos();

    switch (mMedal) {
    case EMedal_Bronze: {
        RPSysEffect effect("Scm_medalbronze_flash", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }
    case EMedal_Silver: {
        RPSysEffect effect("Scm_medalsilver_flash", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }
    case EMedal_Gold: {
        RPSysEffect effect("Scm_medalgold_flash", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }
    case EMedal_Platinum: {
        RPSysEffect effect("Scm_medalplatinum_flash", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }
    }
}
