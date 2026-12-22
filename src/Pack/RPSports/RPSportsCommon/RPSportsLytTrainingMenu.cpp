#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTrainingMenuScene/RPSportsTrainingMenuScene.h>
#include <Pack/RPSystem/RPSportsSystemData.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// The functions are written in reverse address order (-inline deferred).

// TODO: Use the RPSportsLytMenuFrame class once that unit is decompiled
extern "C" void fn_801D6160(RPSportsLytMenuFrame* pFrame, u32 id,
                            RPSysMessage* pMessage, u32 group, u32 idx,
                            int argc, ...);
extern "C" void fn_801D6224(RPSportsLytMenuFrame* pFrame, u32 id, bool force,
                            RPSysMessage* pMessage, u32 group, u32 idx,
                            int argc, ...);
extern "C" void fn_801D6358(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D636C(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D6AE4(RPSportsLytMenuFrame* pFrame, u32 id,
                            RPSysMessage* pMessage, u32 group, u32 idx,
                            int argc, ...);
extern "C" void fn_801D6E40(RPSportsLytMenuFrame* pFrame, u32 id, bool force,
                            RPSysMessage* pMessage, u32 group, u32 idx,
                            int argc, ...);
extern "C" void fn_801D715C(RPSportsLytMenuFrame* pFrame);
extern "C" int fn_801D71E0(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D7210(RPSportsLytMenuFrame* pFrame, u32 playerFlag);
extern "C" void fn_801D7220(RPSportsLytMenuFrame* pFrame, bool focus,
                            int controller);
extern "C" int fn_801D72EC(RPSportsLytMenuFrame* pFrame,
                           const nw4r::math::VEC2& rPos);
extern "C" int fn_801D7374(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D79F0(RPSportsLytMenuFrame* pFrame);

extern "C" u32 fn_801D0120(s32 player);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

/**
 * @brief Pane names of a game button
 */
struct ButtonPane {
    const char* pPane;     // at 0x0
    const char* pBounding; // at 0x4
    const char* pCover;    // at 0x8
};

/**
 * @brief Sport IDs used by the scenes
 */
enum ESport {
    ESport_Bsb,
    ESport_Tns,
    ESport_Gol,
    ESport_Box,
    ESport_Bow,
};

} // namespace

static ButtonPane sButtonPanes[RPSportsLytTrainingMenu::BUTTON_NUM] = {
    {"P_gameButton_00", "B_gameButton_00", "?????"},
    {"P_gameButton_01", "B_gameButton_01", "P_cover_01"},
    {"P_gameButton_02", "B_gameButton_02", "P_cover_02"},
    {"P_gameButton_03", "B_gameButton_03", "?????"},
    {"P_gameButton_04", "B_gameButton_04", "P_cover_04"},
    {"P_gameButton_05", "B_gameButton_05", "P_cover_05"},
    {"P_gameButton_06", "B_gameButton_06", "??????"},
    {"P_gameButton_07", "B_gameButton_07", "P_cover_07"},
    {"P_gameButton_08", "B_gameButton_08", "P_cover_08"},
    {"P_gameButton_09", "B_gameButton_09", "??????"},
    {"P_gameButton_10", "B_gameButton_10", "P_cover_10"},
    {"P_gameButton_11", "B_gameButton_11", "P_cover_11"},
    {"P_gameButton_12", "B_gameButton_12", "??????"},
    {"P_gameButton_13", "B_gameButton_13", "P_cover_13"},
    {"P_gameButton_14", "B_gameButton_14", "P_cover_14"},
};

static const char* sSportPanes[RPSportsLytTrainingMenu::SPORT_NUM] = {
    "W_sports_00", "W_sports_01", "W_sports_02", "W_sports_03", "W_sports_04",
};

static const char* sSportTexts[RPSportsLytTrainingMenu::SPORT_NUM] = {
    "T_sportsName_00", "T_sportsName_01", "T_sportsName_02",
    "T_sportsName_03", "T_sportsName_04",
};

static const char* sSportAnms[3] = {
    "training_00_sportsTitle_00.brlan",
    "training_00_upSportsTitle_00.brlan",
    "training_00_downSportsTitle_00.brlan",
};

static const char* sButtonAnms[3] = {
    "training_00_Button_00.brlan",
    "training_00_activeButton_00.brlan",
    "training_00_pushButton_00.brlan",
};

static const char* sOpenAnm = "training_00_open_00.brlan";
// Unused, but its string is in the unit's string pool at this point
static const char* sScenePane = "N_scene_00";

static const MsgId sSportMsgs[RPSportsLytTrainingMenu::SPORT_NUM] = {
    {0x721A, 0}, {0x721B, 0}, {0x721C, 0}, {0x721D, 0}, {0x721E, 0},
};

//! Screen title, then the two captions of the back button
static const MsgId sFrameMsgs[3] = {
    {0x7210, 0},
    {0x1C2, 1},
    {0x1C2, 0},
};

//! Game names, then the text for a game that is not open yet
static const MsgId sGameMsgs[RPSportsLytTrainingMenu::BUTTON_NUM + 1] = {
    {0x722E, 0},
    {0x722F, 0},
    {0x7230, 0},
    {0x7231, 0},
    {0x7233, 0},
    {0x7232, 0},
    {0x7234, 0},
    {0x7236, 0},
    {0x7235, 0},
    {0x7237, 0},
    {0x7238, 0},
    {0x7239, 0},
    {0x723C, 0},
    {0x723B, 0},
    {0x723A, 0},
    {0x727E, 0},
};

void RPSportsLytTrainingMenu::VF_0xC() {}

void RPSportsLytTrainingMenu::Create() {
    mpResAccessor = RPSysLytResAccessor::create();
    mKeyFocus = 0;
    mFocus = 0;
    mSelect = 0;
}

void RPSportsLytTrainingMenu::Load(EGG::Archive* pLocal,
                                   EGG::Archive* pStaticLocal,
                                   EGG::Archive* pCommon) {
    void* pBinary =
        RPSysResourceManager::GetFileFromArchive(pLocal, "training.arc");
    mpResAccessor->mountArchive(pBinary);

    mpLayout = RPSysLayout::create(NULL, mpResAccessor, "training_00.brlyt");

    mpInFrameAnm = mpLayout->createAnmObj(NULL, mpResAccessor,
                                          "training_00_inFrame_00.brlan");
    mpInFrameAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInFrameAnm, "N_scene_00", true);
    mTimer = (mpInFrameAnm->getEndFrame() - mpInFrameAnm->getStartFrame()) /
             mpInFrameAnm->getRate();

    mCursor.Load(pStaticLocal);

    pBinary = RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pBinary);
    CreateButtons(mpLayout);
    pBinary = RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pBinary);

    void* pEffect = RPSysResourceManager::GetFileFromArchive(
        pCommon, "Effect/sports_training.breff");
    void* pTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, "Effect/sports_training.breft");
    RPSportsTrainingMenuScene::GetInstance()
        ->getEffectCreator()
        ->setEffectResource(pEffect, pTexture);

    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE) {
        mpOpenEffect = new RPSysEffect("Str_panel_open", 2, 0);
    } else {
        mpOpenEffect = new RPSysEffect("Str_panel_open_std", 2, 0);
    }
}

inline void RPSportsLytTrainingMenu::SetupTexts() {
    for (int i = 0; i < SPORT_NUM; i++) {
        mpSportText[i] = mpLayout->findTextBox(sSportTexts[i]);
        mpSportText[i]->setMessage(mpSportsMessage, sSportMsgs[i].group,
                                   sSportMsgs[i].idx, 0);
    }
}

void RPSportsLytTrainingMenu::Reset() {
    InitSelect();
    UpdateGameOpen();
    SetupButtons(mpLayout);

    mIsPointerValid = true;
    mIsKeyMode = false;

    mCursor.Reset();
    mpFocusPane = NULL;

    SetupTexts();

    mState = EState_Select;

    mpRootPane = mpLayout->findPane("RootPane");
    mpRootPane->SetVisible(false);

    mIsFocusSePlayed = false;
    mFrameTimer = 20;

    mpButtonMgr->ResetAnm(mpLayout);
    mpSportButtonMgr->ResetAnm(mpLayout);
    mCursor.SetEnable(false);
}

/**
 * @brief Selects the game that was played last
 */
void RPSportsLytTrainingMenu::InitSelect() {
    int mode = RPSportsStaticMem::instance()->mMode;
    int game = RPSportsStaticMem::instance()->mUnkC;
    int sport = RPSportsStaticMem::instance()->mUnk4;

    mNewGame = -1;
    for (int i = 0; i < BUTTON_NUM; i++) {
        mIsOpen[i] = true;
    }

    switch (sport) {
    case ESport_Bsb:
        sport = 1;
        break;
    case ESport_Tns:
        sport = 0;
        break;
    case ESport_Gol:
        sport = 3;
        break;
    case ESport_Box:
        sport = 4;
        break;
    case ESport_Bow:
        sport = 2;
        break;
    }

    if (mode == 2) {
        mSelect = 0;
    } else {
        mSelect = sport * GAME_NUM + game;
    }
}

/**
 * @brief Reads which games are open and finds the one that has just opened
 *
 * @return Whether saving has started
 */
bool RPSportsLytTrainingMenu::UpdateGameOpen() {
    mpSaveDataMgr = NULL;
    mpSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);

    RPSportsSystemData data = mpSaveDataMgr->getSportsSystemData();

    int last = 0;
    for (int i = 0; i < BUTTON_NUM; i++) {
        if (data.isGameOpen(i) && i % GAME_NUM != 0) {
            last = i;
        }
    }

    if (data.isGameOpenDemo(last) != true) {
        if (last % GAME_NUM != 0) {
            data.setGameOpenDemo(last, true);
            mNewGame = last;
        }
    } else {
        mNewGame = -1;
    }

    for (int i = 0; i < SPORT_NUM; i++) {
        for (int j = 0; j < GAME_NUM; j++) {
            int idx = j + i * GAME_NUM;
            if (j == 0) {
                mIsOpen[idx] = true;
                data.setGameOpenDemo(idx, true);
            } else if (data.isGameOpenDemo(idx) == true) {
                mIsOpen[idx] = true;
            } else {
                mIsOpen[idx] = false;
            }
        }
    }

    for (int i = 0; i < BUTTON_NUM; i++) {
        data.setGameOpen(i, false);
    }

    mpSaveDataMgr->setSportsSystemData(data);
    return mpSaveDataMgr->saveAsync();
}

/**
 * @brief Reads the pointer position
 *
 * @return Whether the pointer is valid
 */
bool RPSportsLytTrainingMenu::UpdatePointer() {
    EGG::CoreStatus status =
        *RPSysCoreController::getActiveController()->getCoreStatus();

    ClearPointerPos();

    if (status.dpd_valid_fg > 0) {
        const EGG::Vector2f& rPos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
        mPointerPos.x = rPos.x;
        mPointerPos.y = rPos.y;
        mPointerRatio = ToScreenRatio(mPointerPos);
        return true;
    }

    return false;
}

/**
 * @brief Divides a position by the screen size
 */
EGG::Vector2f RPSportsLytTrainingMenu::ToScreenRatio(nw4r::math::VEC2 pos) {
    EGG::Vector2f ratio;
    ratio.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    ratio.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    return ratio;
}

/**
 * @brief Gets the game button at a position, or -1
 */
int RPSportsLytTrainingMenu::GetButtonAt(nw4r::math::VEC2 pos) {
    nw4r::math::VEC2 p = pos;
    return mpButtonMgr->GetButtonAt(p, mpLayout);
}

/**
 * @brief Moves the key focus with the D-pad
 *
 * @param idx Returned if the D-pad is not in use
 * @return Focused game, or idx
 */
int RPSportsLytTrainingMenu::CalcKey(int idx) {
    if (mIsKeyMode == true) {
        int sport = mKeyFocus / GAME_NUM;
        int game = mKeyFocus % GAME_NUM;

        if (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_UP | EGG::cCORE_BUTTON_UP)) {
            game--;
        }
        if (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_LEFT | EGG::cCORE_BUTTON_LEFT)) {
            sport--;
        }
        if (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_RIGHT | EGG::cCORE_BUTTON_RIGHT)) {
            sport++;
        }
        if (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_DOWN | EGG::cCORE_BUTTON_DOWN)) {
            game++;
        }

        game = (game + GAME_NUM) % GAME_NUM;
        sport = (sport + SPORT_NUM) % SPORT_NUM;
        mKeyFocus = game + sport * GAME_NUM;
        return mKeyFocus;
    }

    if ((RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_UP | EGG::cCORE_BUTTON_UP)) ||
        (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_DOWN | EGG::cCORE_BUTTON_DOWN)) ||
        (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_LEFT | EGG::cCORE_BUTTON_LEFT)) ||
        (RPSysCoreController::getActiveController()->getCursorTrig() & (EGG::cCORE_FSSTICK_RIGHT | EGG::cCORE_BUTTON_RIGHT))) {
        mIsKeyMode = true;
        mKeyFocus = mSelect;
        return mKeyFocus;
    }

    return idx;
}

void RPSportsLytTrainingMenu::Start() {
    SetupCovers();

    if (mNewGame != -1) {
        mButtonState = EButtonState_WaitOpen;
    } else {
        mButtonState = EButtonState_WaitSelect;
    }

    mState = EState_Select;
    mTimer = (mpInFrameAnm->getEndFrame() - mpInFrameAnm->getStartFrame()) /
             mpInFrameAnm->getRate();
    mpInFrameAnm->play();
    mpRootPane->SetVisible(true);

    fn_801D715C(mpMenuFrame);
    fn_801D6E40(mpMenuFrame, 0, true, mpCommonMessage, sFrameMsgs[1].group,
                sFrameMsgs[1].idx, 0);
}

void RPSportsLytTrainingMenu::Hide() {
    mpRootPane->SetVisible(false);
    mpButtonMgr->ResetAnm(mpLayout);
    mpSportButtonMgr->ResetAnm(mpLayout);
    mCursor.SetEnable(false);
}

void RPSportsLytTrainingMenu::Show() {
    mButtonState = EButtonState_WaitSelect;
    mState = EState_Select;
    mpRootPane->SetVisible(true);
    ResetInput();

    fn_801D6E40(mpMenuFrame, 0, true, mpCommonMessage, sFrameMsgs[1].group,
                sFrameMsgs[1].idx, 0);
}

bool RPSportsLytTrainingMenu::IsBack() const {
    return mState == EState_Back;
}

bool RPSportsLytTrainingMenu::IsDecided() const {
    return mState == EState_Decided;
}

void RPSportsLytTrainingMenu::SetPos(nw4r::math::VEC2 pos) {
    mpRootPane->SetTranslate(pos);
}

inline void RPSportsLytTrainingMenu::PlayCursorSe(const char* pName) {
    if (mIsKeyMode == true) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(
                pName, mCursor.GetTargetScreenPos(), 0.5f,
                fn_801D0120(RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(
                pName, mPointerRatio, 0.5f,
                fn_801D0120(RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
    }
}

inline void RPSportsLytTrainingMenu::StartDecide(int idx) {
    mButtonState = EButtonState_Decide;
    if (mIsOpen[idx] == true) {
        mpButtonMgr->StartAnm(idx, 3, mpLayout);
    } else {
        mpButtonMgr->StartAnm(idx, 7, mpLayout);
    }
    mTimer = mpButtonMgr->GetAnmFrameNum(idx);
}

/**
 * @brief Gets the center of a pane at the specified depth
 */
static inline nw4r::math::VEC3 GetPaneCenter(const nw4r::lyt::Pane* pPane,
                                             f32 z) {
    nw4r::math::VEC2 pos = RPSportsLayoutUtility::GetPaneCenter(pPane);
    return nw4r::math::VEC3(pos.x, pos.y, z);
}

/**
 * @brief Updates the game select state from the pointer and buttons
 */
void RPSportsLytTrainingMenu::CalcInput() {
    if (mState != EState_Select) {
        return;
    }

    mIsPointerValid = UpdatePointer();

    if (mButtonState == EButtonState_Decide) {
        if (mTimer < 0) {
            mState = EState_Decided;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_WIN_OPEN_01");
            mpButtonMgr->ResetAnm(mpLayout);
            mpSportButtonMgr->ResetAnm(mpLayout);
            mCursor.SetEnable(false);
        } else {
            mTimer--;
        }
    } else if (mButtonState == EButtonState_Back) {
        if (fn_801D71E0(mpMenuFrame)) {
            mState = EState_Back;
        }
    } else if (mButtonState == EButtonState_WaitOpen) {
        if (mTimer < 0) {
            mpSaveDataMgr->isAsyncFinish();
            if (mpSaveDataMgr == NULL || mpSaveDataMgr->isAsyncFinish()) {
                mpOpenButtonMgr->StartAnm(0, 1, mpLayout);
                mTimer = mpOpenButton->GetAnmFrameNum();
                mButtonState = EButtonState_Open;

                mpOpenEffect->create();
                mpOpenEffect->setDisableCalcDraw(false);
                mpOpenEffect->setPos(
                    GetPaneCenter(mpOpenButton->GetPane(), -120.0f));

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COMMON_SE_TR_TrainingPanelOpen");
            }
        } else {
            mTimer--;
        }
    } else if (mButtonState == EButtonState_Open) {
        if (mTimer < 0) {
            if (mNewGame != -1) {
                mpOpenButton->SetVisible(false);
                mNewGame = -1;
                mButtonState = EButtonState_WaitSelect;
                mTimer = 60;
            }
        } else {
            mTimer--;
        }
    } else if (mButtonState == EButtonState_WaitSelect) {
        if (mTimer < 0) {
            if (mpSaveDataMgr == NULL || mpSaveDataMgr->isAsyncFinish()) {
                mButtonState = EButtonState_Select;
                ResetInput();
                fn_801D636C(mpMenuFrame);

                UpdatePointer();
                int idx = GetButtonAt(mPointerPos);

                if (idx == -1) {
                    if (!fn_801D72EC(mpMenuFrame, mPointerPos)) {
                        SetFocus(mKeyFocus);
                        idx = mKeyFocus;
                        if (mIsOpen[idx] == true) {
                            fn_801D6160(mpMenuFrame, 1, mpSportsMessage,
                                        sGameMsgs[idx].group,
                                        sGameMsgs[idx].idx, 0);
                        } else {
                            fn_801D6160(mpMenuFrame, 1, mpSportsMessage,
                                        sGameMsgs[BUTTON_NUM].group,
                                        sGameMsgs[BUTTON_NUM].idx, 0);
                        }
                    } else {
                        fn_801D6160(mpMenuFrame, 0, mpSportsMessage, 1, 0, 0);
                    }
                } else if (idx != -1) {
                    SetFocus(idx);
                    if (mIsOpen[idx] == true) {
                        fn_801D6160(mpMenuFrame, 1, mpSportsMessage,
                                    sGameMsgs[idx].group, sGameMsgs[idx].idx,
                                    0);
                    } else {
                        fn_801D6160(mpMenuFrame, 1, mpSportsMessage,
                                    sGameMsgs[BUTTON_NUM].group,
                                    sGameMsgs[BUTTON_NUM].idx, 0);
                    }
                    mCursor.SetEnable(false);
                }

                mFocus = idx;
                if (idx != -1) {
                    mSelect = idx;
                }
            }
        } else {
            mTimer--;
        }
    } else {
        mCursor.SetEnable(false);

        if (RPSysCoreController::getActiveController()->downTrigger(
                WPAD_BUTTON_B | WPAD_BUTTON_MINUS) &&
            fn_801D7374(mpMenuFrame)) {
            mpButtonMgr->ResetAnm(mpLayout);
            mpSportButtonMgr->ResetAnm(mpLayout);
            mCursor.SetEnable(false);
            mButtonState = EButtonState_Back;
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
            fn_801D7210(mpMenuFrame,
                        fn_801D0120(RPSysCoreController::getActiveController()
                                        ->getPlayerNo()));
            fn_801D6358(mpMenuFrame);
            return;
        }

        if (RPSysCoreController::getActiveController()->downTrigger(
                WPAD_BUTTON_A) &&
            mFocus != -1) {
            if (mIsOpen[mFocus] == true) {
                PlayCursorSe("RP_COMMON_SE_KEY_A_02_CTSP");
                PlayCursorSe("RP_COMMON_SE_KEY_A_02_TVSP");

                StartDecide(mFocus);
                fn_801D6358(mpMenuFrame);
            } else {
                PlayCursorSe("RP_COMMON_SE_KEY_NG_Decide_CTSP");
                PlayCursorSe("RP_COMMON_SE_KEY_NG_Decide_TVSP");
            }
            return;
        }

        int idx = GetButtonAt(mPointerPos);

        if (idx != -1) {
            fn_801D7220(mpMenuFrame, false, -1);

            if (idx != mFocus || mIsKeyMode == true) {
                RPSysCoreController::getActiveController()->rumble(
                    RPSysCoreController::cRumblePattern_Cursor);
                PlayFocusSe(idx, mPointerRatio);
            }

            mIsKeyMode = false;
            mPointed = 2;
            SetFocus(idx);
        } else if (idx == -1) {
            if (fn_801D72EC(mpMenuFrame, mPointerPos)) {
                mIsKeyMode = false;
                SetFocus(idx);

                if (RPSysCoreController::getActiveController()->downTrigger(
                        WPAD_BUTTON_A) &&
                    fn_801D7374(mpMenuFrame)) {
                    mButtonState = EButtonState_Back;
                    fn_801D7210(
                        mpMenuFrame,
                        fn_801D0120(RPSysCoreController::getActiveController()
                                        ->getPlayerNo()));
                    RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
                } else if (mPointed == 2) {
                    mPointed = 0;
                    RPSysCoreController::getActiveController()->rumble(
                        RPSysCoreController::cRumblePattern_Cursor);
                    fn_801D7220(mpMenuFrame, true, -1);
                    PlayFocusSe(0, mPointerRatio);
                }

                fn_801D6160(mpMenuFrame, 0, mpSportsMessage, 1, 0, 0);
            } else {
                mPointed = 2;
                fn_801D7220(mpMenuFrame, false, -1);

                idx = CalcKey(idx);
                if (mIsKeyMode == true) {
                    mCursor.SetEnable(true);
                }
                SetFocus(idx);

                if (idx != mFocus && idx != -1) {
                    EGG::Vector2f pos = mCursor.GetTargetScreenPos();
                    PlayFocusSe(idx, pos);
                } else if (idx == -1) {
                    fn_801D6160(mpMenuFrame, 0, mpSportsMessage, 1, 0, 0);
                }
            }
        }

        mFocus = idx;
        if (idx != -1) {
            mSelect = idx;
        }
    }
}

/**
 * @brief Tests whether two games belong to the same sport
 */
inline bool RPSportsLytTrainingMenu::IsSameSport(s32 idx1, s32 idx2) {
    if (idx1 / GAME_NUM != idx2 / GAME_NUM) {
        return false;
    }
    if ((idx1 < 0 && idx2 >= 0) || (idx2 < 0 && idx1 >= 0)) {
        return false;
    }
    return true;
}

/**
 * @brief Highlights a game and its sport, and shows its name
 *
 * @param idx Game, or -1 for none
 */
void RPSportsLytTrainingMenu::SetFocus(int idx) {
    if (mFocus == idx) {
        return;
    }

    if (mFocus != -1) {
        if (mIsOpen[mFocus] == true) {
            mpButtonMgr->StartAnm(mFocus, 2, mpLayout);
        } else {
            mpButtonMgr->StartAnm(mFocus, 6, mpLayout);
        }
    }

    if (idx != -1) {
        if (mIsOpen[idx] == true) {
            mpButtonMgr->StartAnm(idx, 1, mpLayout);
        } else {
            mpButtonMgr->StartAnm(idx, 5, mpLayout);
        }

        mpFocusPane = mpButtonMgr->GetBoundingPane(idx);
        if (mpFocusPane != NULL) {
            mCursor.SetTarget(mpFocusPane);
        }

        if (mIsOpen[idx] == true) {
            fn_801D6224(mpMenuFrame, 0, true, mpSportsMessage,
                        sGameMsgs[idx].group, sGameMsgs[idx].idx, 0);
        } else {
            fn_801D6224(mpMenuFrame, 0, true, mpSportsMessage,
                        sGameMsgs[BUTTON_NUM].group, sGameMsgs[BUTTON_NUM].idx,
                        0);
        }
    }

    if (!IsSameSport(mFocus, idx)) {
        if (mFocus != -1) {
            mpSportButtonMgr->StartAnm(mFocus / GAME_NUM, 2, mpLayout);
        }
        if (idx != -1) {
            mpSportButtonMgr->StartAnm(idx / GAME_NUM, 1, mpLayout);
        }
    }
}

void RPSportsLytTrainingMenu::CreateButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < BUTTON_NUM; i++) {
        mpButtons[i] = new RPUtlLytButton();

        mpButtons[i]->SetAnmObj(
            2, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[1]));
        mpButtons[i]->SetAnmObj(
            1, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[1]));
        mpButtons[i]->SetAnmObj(
            3, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[2]));
        mpButtons[i]->SetAnmObj(
            6, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[0]));
        mpButtons[i]->SetAnmObj(
            5, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[0]));
        mpButtons[i]->SetAnmObj(
            7, pLayout->createAnmObj(NULL, mpResAccessor, sButtonAnms[0]));

        if (mIsOpen[i] == true) {
            mpButtons[i]->SetDefaultAnm(2);
        } else {
            mpButtons[i]->SetDefaultAnm(6);
        }
    }

    mpSportButtonMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < SPORT_NUM; i++) {
        mpSportButtons[i] = new RPUtlLytButton();
        mpSportButtons[i]->SetBringToFront(false);

        mpSportButtons[i]->SetAnmObj(
            2, pLayout->createAnmObj(NULL, mpResAccessor, sSportAnms[1]));
        mpSportButtons[i]->SetAnmObj(
            1, pLayout->createAnmObj(NULL, mpResAccessor, sSportAnms[1]));
    }

    mpOpenButtonMgr = new RPSportsLayoutButtonMgr();
    mpOpenButton = new RPUtlLytButton();
    mpOpenButton->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpResAccessor, sOpenAnm));
}

void RPSportsLytTrainingMenu::SetupButtons(RPSysLayout* pLayout) {
    mButtonState = 0;

    for (int i = 0; i < SPORT_NUM; i++) {
        for (int j = 0; j < GAME_NUM; j++) {
            int idx = j + i * GAME_NUM;
            mpButtons[idx]->SetPane(pLayout->findPane(sButtonPanes[idx].pPane));
            mpButtons[idx]->SetBoundingPane(
                pLayout->findPane(sButtonPanes[idx].pBounding));
            mpButtonMgr->Add(idx, mpButtons[idx]);
            mpButtons[idx]->SetKeepFrame(true);
        }
    }

    for (int i = 0; i < SPORT_NUM; i++) {
        mpSportButtons[i]->SetPane(pLayout->findPane(sSportPanes[i]));
        mpSportButtonMgr->Add(i, mpSportButtons[i]);
    }
}

/**
 * @brief Shows the covers of the games that are not open
 */
void RPSportsLytTrainingMenu::SetupCovers() {
    RPSysLayout* pLayout = mpLayout;

    for (int i = 0; i < SPORT_NUM; i++) {
        for (int j = 1; j < GAME_NUM; j++) {
            int idx = j + i * GAME_NUM;
            nw4r::lyt::Pane* pPane = pLayout->findPane(sButtonPanes[idx].pCover);
            if (mIsOpen[idx] == true && idx != mNewGame) {
                pPane->SetVisible(false);
            } else {
                pPane->SetVisible(true);
            }
        }
    }

    if (mNewGame != -1) {
        mpOpenButton->SetPane(pLayout->findPane(sButtonPanes[mNewGame].pCover));
        mpOpenButtonMgr->Add(0, mpOpenButton);
    }
}

void RPSportsLytTrainingMenu::Calc() {
    mIsPointerValid = UpdatePointer();

    if (mFrameTimer == 0) {
        fn_801D79F0(mpMenuFrame);
        fn_801D6AE4(mpMenuFrame, 0, mpSportsMessage, sFrameMsgs[0].group,
                    sFrameMsgs[0].idx, 0);
        mFrameTimer--;
    } else if (mFrameTimer > 0) {
        mFrameTimer--;
    }

    mpLayout->calc();

    if (mpFocusPane != NULL) {
        mCursor.SetTarget(mpFocusPane);
    }
    mCursor.Calc();

    mpOpenEffect->update();
}

void RPSportsLytTrainingMenu::Draw() {
    mpLayout->draw();
}

void RPSportsLytTrainingMenu::VF_0x1C() {}

/**
 * @brief Plays the cursor sound, which differs when the sport changes
 *
 * @param idx New game
 * @param pos Sound position (unused)
 */
void RPSportsLytTrainingMenu::PlayFocusSe(int idx, nw4r::math::VEC2 pos) {
    EGG::Vector2f p = pos;

    if (mSelect / GAME_NUM != idx / GAME_NUM) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_01");
    }

    mIsFocusSePlayed = true;
}

/**
 * @brief Moves the pointer off the screen
 * @details Always inlined, so the linker strips this copy. That it was a
 * function is a guess: its place at the end of the file puts -5000.0f first in
 * the unit's constants, as in the original.
 */
void RPSportsLytTrainingMenu::ClearPointerPos() {
    mPointerPos.x = -5000.0f;
    mPointerPos.y = -5000.0f;
}
