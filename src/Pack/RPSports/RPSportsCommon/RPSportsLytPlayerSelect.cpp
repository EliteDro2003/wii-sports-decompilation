#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytBounding.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysLytWindow.h>
#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerSelect.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Constructor
 */
RPSportsLytPlayerSelect::RPSportsLytPlayerSelect() {
    for (int i = 0; i < EButton_Max; i++) {
        mButtonStates[i] = EButtonState_None;
    }

    mpLayout = NULL;

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = NULL;
    }
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Archive holding playerSelect.arc
 */
void RPSportsLytPlayerSelect::Load(EGG::Archive* pArchive) {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
                                pArchive, "playerSelect.arc", NULL),
                            NULL);
    mpLayout = RPSysLayout::create(NULL, pAccessor, "playerSelect_00.brlyt");

    const char* anmNames[EAnm_Max] = {
        "playerSelect_00_inFrame_00.brlan",
        "playerSelect_00_outFrame_00.brlan",
        "playerSelect_00_activeArrow_00.brlan",
        "playerSelect_00_activeArrow_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_activePlayer_00.brlan",
        "playerSelect_00_pushArrow_00.brlan",
        "playerSelect_00_pushArrow_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_pushPlayer_00.brlan",
        "playerSelect_00_moveArrow_00.brlan",
        "playerSelect_00_moveArrow_00.brlan",
        "playerSelect_00_inoutArrow_00.brlan",
        "playerSelect_00_inoutArrow_00.brlan",
        "playerSelect_00_slidePlayer_00.brlan",
        "playerSelect_00_activeButton_00.brlan",
        "playerSelect_00_activeButton_00.brlan",
        "playerSelect_00_activeButton_00.brlan",
        "playerSelect_00_pushButton_00.brlan",
        "playerSelect_00_pushButton_00.brlan",
        "playerSelect_00_pushButton_00.brlan",
        "playerSelect_00_activeButton_01.brlan",
        "playerSelect_00_activeButton_01.brlan",
        "playerSelect_00_activeButton_01.brlan",
        "playerSelect_00_pushButton_01.brlan",
        "playerSelect_00_pushButton_01.brlan",
        "playerSelect_00_pushButton_01.brlan",
        "playerSelect_00_inoutText_00.brlan",
        "playerSelect_00_moveText_00.brlan",
        "playerSelect_00_loopMark_00.brlan",
    };

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    }
}

/**
 * @brief Starts the in animation and resets the buttons
 */
void RPSportsLytPlayerSelect::Reset() {
    mpLayout->unbindAllAnmObj();

    StartIn();
    ResetSlide();

    for (int i = 0; i < EButton_Max; i++) {
        mButtonStates[i] = -1;
        SetButtonState(i, EButtonState_Idle, false);
    }

    ResetArrow();
    SetDrawGroup(EGroup_All);
}

/**
 * @brief Updates the layout
 */
void RPSportsLytPlayerSelect::Calc() {
    mpLayout->calc();
}

/**
 * @brief Draws the background
 */
void RPSportsLytPlayerSelect::Draw() {
    SetDrawGroup(EGroup_Back);
    mpLayout->draw();
}

/**
 * @brief Draws the arrows
 */
void RPSportsLytPlayerSelect::DrawArrow() {
    SetDrawGroup(EGroup_Arrow);
    mpLayout->draw();
    SetDrawGroup(EGroup_All);
}

/**
 * @brief Sets up the player number text and the player color
 *
 * @param pMessage Message holder
 * @param player Player index
 * @param single Whether only one player takes part
 */
void RPSportsLytPlayerSelect::SetPlayer(RPSysMessage* pMessage, u32 player,
                                        bool single) {
    RPSysLytTextBox* pTextBox = mpLayout->findTextBox("T_playerSelect");

    if (single) {
        pTextBox->setMessage(pMessage, 600, 1);
    } else {
        wchar_t number[8];
        RPSysStringUtility::GetStringHalfSizeNumber(player + 1, number, 8);
        pTextBox->setMessage(pMessage, 600, 0, 1, number);
    }

    SetPlayerColor(player);
}

/**
 * @brief Sets the text of the buttons and of the message window
 *
 * @param pMessage Message holder
 */
void RPSportsLytPlayerSelect::SetMessage(RPSysMessage* pMessage) {
    mpLayout->findTextBox("T_button_00")->setMessage(pMessage, 610, 0);
    mpLayout->findTextBox("T_button_01")->setMessage(pMessage, 611, 0);
    mpLayout->findTextBox("T_button_02")->setMessage(pMessage, 612, 0);
    mpLayout->findTextBox("T_message_00")->setMessage(pMessage, 613, 0);
}

/**
 * @brief Starts the out animation
 */
void RPSportsLytPlayerSelect::StartOut() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_scene_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_In], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_Out], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Out], pPane, false);
    mpAnms[EAnm_Out]->play();
}

/**
 * @brief Tests whether the in or out animation is playing
 */
bool RPSportsLytPlayerSelect::IsPlayingInOut() {
    if (mpAnms[EAnm_In]->isPlaying() || mpAnms[EAnm_Out]->isPlaying()) {
        return true;
    }

    return false;
}

/**
 * @brief Tests whether a screen position is inside of a button
 *
 * @param button Button index
 * @param rPos Screen position
 */
bool RPSportsLytPlayerSelect::IsInsideButton(int button,
                                             const EGG::Vector2f& rPos) {
    const char* paneNames[] = {
        "B_button_00", "B_button_01", "B_button_02", "B_arrowR_00",
        "B_arrowL_00", "B_face_00",   "B_face_01",   "B_face_02",
        "B_face_03",   "B_face_04",   "B_face_05",   "B_face_06",
        "B_face_07",   "B_face_08",   "B_face_09"};

    return mpLayout->isInsideBounding(
        RPSysLayout::castToBounding(mpLayout->findPane(paneNames[button])),
        rPos);
}

/**
 * @brief Changes the state of a button
 *
 * @param button Button index
 * @param state New state
 * @param force Whether to restart the current state
 */
void RPSportsLytPlayerSelect::SetButtonState(int button, int state,
                                             bool force) {
    if (button >= EButton_ArrowR) {
        SetFaceButtonState(button, state);
    } else {
        SetBottomButtonState(button, state, force);
    }
}

/**
 * @brief Gets the bounding pane of a button
 *
 * @param button Button index
 */
nw4r::lyt::Pane* RPSportsLytPlayerSelect::GetButtonPane(int button) {
    const char* paneNames[] = {
        "B_button_00", "B_button_01", "B_button_02", "B_arrowR_00",
        "B_arrowL_00", "B_face_00",   "B_face_01",   "B_face_02",
        "B_face_03",   "B_face_04",   "B_face_05",   "B_face_06",
        "B_face_07",   "B_face_08",   "B_face_09"};

    return mpLayout->findPane(paneNames[button]);
}

/**
 * @brief Tests whether no push animation is playing
 */
bool RPSportsLytPlayerSelect::IsFinishedPush() {
    for (int i = EAnm_PushArrow; i < EAnm_MoveArrow; i++) {
        if (mpAnms[i]->isPlaying()) {
            return false;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mpAnms[EAnm_PushButton0 + i]->isPlaying()) {
            return false;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mpAnms[EAnm_PushButton1 + i]->isPlaying()) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Tests whether no active animation is playing
 */
bool RPSportsLytPlayerSelect::IsFinishedActive() {
    for (int i = EAnm_ActiveArrow; i < EAnm_PushArrow; i++) {
        if (mpAnms[i]->isPlaying()) {
            return false;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mpAnms[EAnm_ActiveButton0 + i]->isPlaying()) {
            return false;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (mpAnms[EAnm_ActiveButton1 + i]->isPlaying()) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Stops the Mii faces at one end of the slide animation
 *
 * @param first Whether to stop at the first frame
 */
void RPSportsLytPlayerSelect::StopSlide(bool first) {
    if (first) {
        mpAnms[EAnm_SlidePlayer]->play();
        mpAnms[EAnm_SlidePlayer]->stop();
    } else {
        mpAnms[EAnm_SlidePlayer]->playFromEnd();
        mpAnms[EAnm_SlidePlayer]->stop();
    }
}

/**
 * @brief Starts sliding the Mii faces
 *
 * @param forward Animation direction
 */
void RPSportsLytPlayerSelect::StartSlide(bool forward) {
    if (forward) {
        mpAnms[EAnm_SlidePlayer]->play();
        mpAnms[EAnm_SlidePlayer]->setRate(1.0f);
    } else {
        mpAnms[EAnm_SlidePlayer]->playFromEnd();
        mpAnms[EAnm_SlidePlayer]->setRate(-1.0f);
    }
}

/**
 * @brief Tests whether the Mii faces are sliding
 */
bool RPSportsLytPlayerSelect::IsPlayingSlide() {
    return mpAnms[EAnm_SlidePlayer]->isPlaying();
}

/**
 * @brief Shows or hides an arrow
 *
 * @param side 0 for the left arrow, 1 for the right arrow
 * @param show Whether to show the arrow
 * @param force Whether to skip the test for the current state
 */
void RPSportsLytPlayerSelect::ShowArrow(int side, bool show, bool force) {
    int idx = EAnm_InOutArrow + 1 - side;

    if (force || (show && mpAnms[idx]->getFrame() >
                              mpAnms[idx]->getFrameMax() - 2.0f) ||
        (!show && mpAnms[idx]->getFrame() < 1.0f)) {
        const char* paneNames[] = {"P_arrowL_00", "P_arrowR_00"};
        nw4r::lyt::Pane* pPane = mpLayout->findPane(paneNames[side]);

        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_ActiveArrow + 1 - side],
                                        pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_PushArrow + 1 - side],
                                        pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[idx], pPane);
        RPSysLayout::forceBindAnmObjToPane(mpAnms[idx], pPane);

        if (force) {
            if (show) {
                mpAnms[idx]->play();
                mpAnms[idx]->setRate(-1.0f);
                mpAnms[EAnm_MoveArrow + 1 - side]->play(-1);
            } else {
                mpAnms[idx]->playFromEnd();
                mpAnms[idx]->setRate(1.0f);
            }
        } else if (show) {
            mpAnms[idx]->playFromEnd();
            mpAnms[idx]->setRate(-1.0f);
            mpAnms[EAnm_MoveArrow + 1 - side]->play(-1);
        } else {
            mpAnms[idx]->play();
            mpAnms[idx]->setRate(1.0f);
        }

        mButtonStates[EButton_ArrowL - side] = EButtonState_Idle;
    }
}

/**
 * @brief Fades the message text in or out
 * @details The animation is the one that hides the text. It plays backwards to
 * show it.
 *
 * @param in Whether to show the text
 */
void RPSportsLytPlayerSelect::StartText(bool in) {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_message_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InOutText], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_MoveText], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InOutText], pPane);

    if (in) {
        mpAnms[EAnm_InOutText]->playFromEnd();
        mpAnms[EAnm_InOutText]->setRate(-1.0f);
    } else {
        mpAnms[EAnm_InOutText]->play();
        mpAnms[EAnm_InOutText]->setRate(1.0f);
    }

    mpAnms[EAnm_MoveText]->stop();
}

/**
 * @brief Starts moving the message text
 */
void RPSportsLytPlayerSelect::StartMoveText() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_message_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InOutText], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_MoveText], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_MoveText], pPane);
    mpAnms[EAnm_MoveText]->play();
}

/**
 * @brief Tests whether the message text is animating
 */
bool RPSportsLytPlayerSelect::IsPlayingText() {
    if (mpAnms[EAnm_InOutText]->isPlaying() ||
        mpAnms[EAnm_MoveText]->isPlaying()) {
        return true;
    }

    return false;
}

/**
 * @brief Gets the pane that a Mii model follows
 *
 * @param idx Mii index
 */
nw4r::lyt::Pane* RPSportsLytPlayerSelect::GetModelPane(int idx) {
    const char* paneNames[] = {
        "N_3Dmodel_00", "N_3Dmodel_01", "N_3Dmodel_02", "N_3Dmodel_03",
        "N_3Dmodel_04", "N_3Dmodel_05", "N_3Dmodel_06", "N_3Dmodel_07",
        "N_3Dmodel_08", "N_3Dmodel_09", "N_3Dmodel_10", "N_3Dmodel_11",
        "N_3Dmodel_12", "N_3Dmodel_13", "N_3Dmodel_14", "N_3Dmodel_15",
        "N_3Dmodel_16", "N_3Dmodel_17", "N_3Dmodel_18", "N_3Dmodel_19"};

    return mpLayout->findPane(paneNames[idx]);
}

/**
 * @brief Gets the pane that a Mii face follows
 *
 * @param idx Mii index
 */
nw4r::lyt::Pane* RPSportsLytPlayerSelect::GetFacePane(int idx) {
    const char* paneNames[] = {
        "N_face_00", "N_face_01", "N_face_02", "N_face_03", "N_face_04",
        "N_face_05", "N_face_06", "N_face_07", "N_face_08", "N_face_09",
        "N_face_10", "N_face_11", "N_face_12", "N_face_13", "N_face_14",
        "N_face_15", "N_face_16", "N_face_17", "N_face_18", "N_face_19"};

    return mpLayout->findPane(paneNames[idx]);
}

/**
 * @brief Gets the screen position of a face button
 *
 * @param button Button index
 */
EGG::Vector2f RPSportsLytPlayerSelect::GetFacePos(int button) {
    const char* paneNames[] = {"N_face_00", "N_face_01", "N_face_02",
                               "N_face_03", "N_face_04", "N_face_05",
                               "N_face_06", "N_face_07", "N_face_08",
                               "N_face_09"};

    nw4r::lyt::Pane* pPane =
        mpLayout->findPane(paneNames[button - EButton_Face]);
    nw4r::math::MTX34 mtx = pPane->GetGlobalMtx();
    return EGG::Vector2f(mtx._03, mtx._13);
}

/**
 * @brief Changes the state of an arrow or a face button
 *
 * @param button Button index
 * @param state New state
 */
void RPSportsLytPlayerSelect::SetFaceButtonState(int button, int state) {
    if (state == mButtonStates[button]) {
        return;
    }

    const char* paneNames[] = {
        "P_arrowR_00", "P_arrowL_00", "N_face_00", "N_face_01",
        "N_face_02",   "N_face_03",   "N_face_04", "N_face_05",
        "N_face_06",   "N_face_07",   "N_face_08", "N_face_09"};

    int no = button - EButton_ArrowR;
    int anms[] = {EAnm_ActiveArrow + no, EAnm_ActiveArrow + no,
                  EAnm_PushArrow + no};

    nw4r::lyt::Pane* pPane = mpLayout->findPane(paneNames[no]);
    RPSysLayout::unbindAnmObjToPane(mpAnms[anms[0]], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[anms[1]], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[anms[2]], pPane);

    int idx = anms[state];
    RPSysLayout::forceBindAnmObjToPane(mpAnms[idx], pPane);

    if (state < EButtonState_Push) {
        if (mButtonStates[button] == EButtonState_Push) {
            mpAnms[idx]->play();
        } else {
            mpAnms[idx]->play(-1);
        }

        if (state == EButtonState_Idle) {
            mpAnms[idx]->setRate(-1.0f);

            if (button == EButton_ArrowR) {
                mpAnms[EAnm_MoveArrow]->play(-1);
            } else if (button == EButton_ArrowL) {
                mpAnms[EAnm_MoveArrow + 1]->play(-1);
            }
        } else if (state == EButtonState_Active) {
            mpAnms[idx]->setRate(1.0f);

            if (button == EButton_ArrowR) {
                mpAnms[EAnm_MoveArrow]->stop();
            } else if (button == EButton_ArrowL) {
                mpAnms[EAnm_MoveArrow + 1]->stop();
            }
        }
    } else {
        mpAnms[idx]->play();
    }

    mButtonStates[button] = state;
}

/**
 * @brief Changes the state of one of the three tab buttons
 *
 * @param button Button index
 * @param state New state
 * @param force Whether to restart the current state
 */
void RPSportsLytPlayerSelect::SetBottomButtonState(int button, int state,
                                                   bool force) {
    if (force || (state != mButtonStates[button] &&
                  state + EButtonState_Idle2 != mButtonStates[button])) {
        bool isFirst = false;
        bool isLast = false;

        if (force && state == EButtonState_Push) {
            isFirst = true;
            state = EButtonState_Idle2;
        } else if (force && state == EButtonState_Idle) {
            isFirst = true;
            state = EButtonState_Idle;
        } else if (state == EButtonState_Idle &&
                   mButtonStates[button] == EButtonState_Push) {
            isFirst = true;
            state = EButtonState_Idle2;
        } else if (state == EButtonState_Active &&
                   mButtonStates[button] == EButtonState_Push) {
            isLast = true;
            state = EButtonState_Active2;
        } else if (state == EButtonState_Active &&
                   mButtonStates[button] == EButtonState_Push2) {
            isLast = true;
            state += EButtonState_Idle2;
        } else if (mButtonStates[button] >= EButtonState_Idle2) {
            state += EButtonState_Idle2;
        }

        mButtonStates[button] = state;

        const char* paneNames[] = {"P_button_00", "P_button_01", "P_button_02"};
        int anms[] = {
            EAnm_ActiveButton0 + button, EAnm_ActiveButton0 + button,
            EAnm_PushButton0 + button,   EAnm_ActiveButton1 + button,
            EAnm_ActiveButton1 + button, EAnm_PushButton1 + button};

        nw4r::lyt::Pane* pPane = mpLayout->findPane(paneNames[button]);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[0]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[1]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[2]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[3]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[4]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[5]], pPane);

        int idx = anms[state];
        RPSysLayout::forceBindAnmObjToPane(mpAnms[idx], pPane);

        if (state != EButtonState_Push && state != EButtonState_Push2) {
            mpAnms[idx]->play(-1);

            if (state == EButtonState_Idle || state == EButtonState_Idle2) {
                mpAnms[idx]->setRate(-1.0f);
            } else if (state == EButtonState_Active ||
                       state == EButtonState_Active2) {
                mpAnms[idx]->setRate(1.0f);
            }
        } else {
            mpAnms[idx]->play();
        }

        if (isFirst) {
            mpAnms[idx]->play();
            mpAnms[idx]->setRate(-1.0f);
        } else if (isLast) {
            mpAnms[idx]->playFromEnd();
            mpAnms[idx]->setRate(1.0f);
        }
    }
}

/**
 * @brief Chooses which pane groups are drawn
 *
 * @param group Pane groups to show
 */
void RPSportsLytPlayerSelect::SetDrawGroup(int group) {
    const char* groupNames[] = {"G_arrow_00", "G_back_00"};

    bool visible = true;
    if (group == EGroup_Arrow) {
        visible = false;
    }

    for (int i = 0; i < 2; i++) {
        if (group != EGroup_All) {
            visible ^= true;
        }

        nw4r::lyt::Group* pGroup = mpLayout->findGroup(groupNames[i]);
        if (pGroup != NULL) {
            NW4R_UT_LINKLIST_FOREACH (it, pGroup->GetPaneList(), {
                it->mTarget->SetVisible(visible);
            })
        }
    }
}

// NOTE: The game strips the out-of-line copies of the functions below. The
// order of the strings and tables in .rodata shows that they come last.

/**
 * @brief Starts the in animation
 */
void RPSportsLytPlayerSelect::StartIn() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_scene_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_In], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_Out], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_In], pPane);
    mpAnms[EAnm_In]->play();
}

/**
 * @brief Binds the slide animation and stops it at the first frame
 */
void RPSportsLytPlayerSelect::ResetSlide() {
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_SlidePlayer],
                                  mpLayout->findPane("N_faceAll_00"));
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_SlidePlayer],
                                  mpLayout->findPane("N_faceAll_01"));
    mpAnms[EAnm_SlidePlayer]->play();
    mpAnms[EAnm_SlidePlayer]->stop();
}

/**
 * @brief Starts the loop animation of the arrows and hides them
 */
void RPSportsLytPlayerSelect::ResetArrow() {
    RPSysLayout::forceBindAnmObjToPane(
        mpAnms[EAnm_MoveArrow], mpLayout->findPane("N_arrowR_00"), false);
    RPSysLayout::forceBindAnmObjToPane(
        mpAnms[EAnm_MoveArrow + 1], mpLayout->findPane("N_arrowL_00"), false);

    mpAnms[EAnm_MoveArrow]->play();
    mpAnms[EAnm_MoveArrow + 1]->play();
    mpAnms[EAnm_MoveArrow]->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
    mpAnms[EAnm_MoveArrow + 1]->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);

    ShowArrow(0, false, true);
    ShowArrow(1, false, true);
}

/**
 * @brief Applies a player's color to the frame lines
 *
 * @param player Player index
 */
void RPSportsLytPlayerSelect::SetPlayerColor(u32 player) {
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_LoopMark],
                                  mpLayout->findPane("W_baseLine_01"));
    mpAnms[EAnm_LoopMark]->play();

    const char* windowNames[] = {"W_baseLine_01", "W_baseLine_02",
                                 "W_baseLine_03"};
    for (int i = 0; i < 3; i++) {
        mpLayout->findWindow(windowNames[i])->applyPlayerColor(player, false);
    }
}
