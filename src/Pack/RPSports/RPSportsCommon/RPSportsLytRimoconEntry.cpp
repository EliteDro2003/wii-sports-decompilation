#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytBounding.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytRimoconEntry.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Constructor
 *
 * @param isFourPlayer Whether to use the four player version
 */
RPSportsLytRimoconEntry::RPSportsLytRimoconEntry(bool isFourPlayer)
    : mIsFourPlayer(isFourPlayer) {
    for (int i = 0; i < BUTTON_MAX; i++) {
        mButtonStates[i] = EButtonState_None;
    }

    for (int i = 0; i < PLAYER_MAX; i++) {
        mEntries[i] = -1;
        mNextEntries[i] = 0;
    }

    mpLayout = NULL;

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = NULL;
    }
}

/**
 * @brief Loads the layout and its animations
 *
 * @param pArchive Layout archive
 */
void RPSportsLytRimoconEntry::Load(EGG::Archive* pArchive) {
    // Wii Play has its own archive
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);

    void* pBinary;
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_PartyPack) {
        pBinary = RPSysResourceManager::GetFileFromArchive(
            pArchive, "rimoconEntry_pt.arc");
    } else {
        pBinary = RPSysResourceManager::GetFileFromArchive(pArchive,
                                                           "rimoconEntry.arc");
    }

    pAccessor->mountArchive(pBinary);
    mpLayout = RPSysLayout::create(NULL, pAccessor, "rimoconEntry_00.brlyt");

    // File of each animation, in the order of EAnm
    const char* anmNames[EAnm_Max] = {
        "rimoconEntry_00_inScene_00.brlan",
        "rimoconEntry_00_outScene_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_activeButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_pushButton_00.brlan",
        "rimoconEntry_00_offRimocon_00.brlan",
        "rimoconEntry_00_offRimocon_00.brlan",
        "rimoconEntry_00_offRimocon_00.brlan",
        "rimoconEntry_00_offRimocon_00.brlan",
        "rimoconEntry_00_onRimocon_00.brlan",
        "rimoconEntry_00_onRimocon_00.brlan",
        "rimoconEntry_00_onRimocon_00.brlan",
        "rimoconEntry_00_onRimocon_00.brlan",
        "rimoconEntry_00_inoutScene2_00.brlan",
        "rimoconEntry_00_inoutRimoOn_00.brlan",
        "rimoconEntry_00_loopRimoOff_00.brlan",
        "rimoconEntry_00_loopRimoOff_00.brlan",
        "rimoconEntry_00_loopRimoOff_00.brlan",
        "rimoconEntry_00_loopRimoOff_00.brlan",
        "rimoconEntry_00_off_onRimo_00.brlan",
        "rimoconEntry_00_off_onRimo_00.brlan",
        "rimoconEntry_00_off_onRimo_00.brlan",
        "rimoconEntry_00_off_onRimo_00.brlan",
        "rimoconEntry_00_onOffButton_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
        "rimoconEntry_00_off_onLamp_00.brlan",
    };

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    }
}

/**
 * @brief Goes back to the start and fades in the screen
 */
void RPSportsLytRimoconEntry::Reset() {
    for (int i = 0; i < BUTTON_MAX; i++) {
        mButtonStates[i] = EButtonState_None;
    }

    for (int i = 0; i < PLAYER_MAX; i++) {
        mEntries[i] = -1;
        mNextEntries[i] = 0;
    }

    mpLayout->unbindAllAnmObj();

    // Show the panes of this version
    mpLayout->findPane("N_play4_00")->SetVisible(mIsFourPlayer);
    mpLayout->findPane("N_rimo4_00")->SetVisible(mIsFourPlayer);
    mpLayout->findPane("N_rimocon4")->SetVisible(mIsFourPlayer);
    mpLayout->findPane("N_play2_00")->SetVisible(!mIsFourPlayer);
    mpLayout->findPane("N_rimo2_00")->SetVisible(!mIsFourPlayer);
    mpLayout->findPane("N_rimocon2")->SetVisible(!mIsFourPlayer);

    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_rimoEntry_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InScene], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_OutScene], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InScene], pPane);
    mpAnms[EAnm_InScene]->play();

    for (int i = 0; i < BUTTON_MAX; i++) {
        SetButtonState(i, EButtonState_Off);
    }

    ResetEntryPanel();
}

/**
 * @brief Shows the remotes that were connected or lost
 */
inline void RPSportsLytRimoconEntry::UpdateEntries() {
    for (int i = 0; i < PLAYER_MAX; i++) {
        if (mEntries[i] != mNextEntries[i]) {
            mEntries[i] = mNextEntries[i];
            UpdateMiniRimocon(i, mNextEntries[i]);
            UpdateEntryRimocon(i, mNextEntries[i]);
        }
    }
}

/**
 * @brief Updates the remotes that changed and the layout
 * @details The remotes do not change while the registration panel slides.
 */
void RPSportsLytRimoconEntry::Calc() {
    if (!mpAnms[EAnm_InOutScene2]->isPlaying()) {
        UpdateEntries();
    }

    mpLayout->calc();
}

/**
 * @brief Draws the layout
 */
void RPSportsLytRimoconEntry::Draw() {
    mpLayout->draw();
}

/**
 * @brief Sets the screen's text
 *
 * @param pMessage Common messages
 */
void RPSportsLytRimoconEntry::SetMessage(RPSysMessage* pMessage) {
    // "Select the number of players."
    mpLayout->findTextBox("T_playMenber_00")->setMessage(pMessage, 500, 0);
    // Numbers on the player buttons, for two and for four players
    mpLayout->findTextBox("T_text_04")->setMessage(pMessage, 510, 0);
    mpLayout->findTextBox("T_text_05")->setMessage(pMessage, 511, 0);
    mpLayout->findTextBox("T_text_00")->setMessage(pMessage, 520, 0);
    mpLayout->findTextBox("T_text_01")->setMessage(pMessage, 521, 0);
    mpLayout->findTextBox("T_text_02")->setMessage(pMessage, 522, 0);
    mpLayout->findTextBox("T_text_03")->setMessage(pMessage, 523, 0);
    // "More" and "OK"
    mpLayout->findTextBox("T_text_06")->setMessage(pMessage, 530, 0);
    mpLayout->findTextBox("T_text_07")->setMessage(pMessage, 531, 0);
    // "Wii Remotes", and how to add one (title of the registration panel)
    mpLayout->findTextBox("T_rimocon_00")->setMessage(pMessage, 540, 0);
    mpLayout->findTextBox("T_rimocon_01")->setMessage(pMessage, 541, 0);
}

/**
 * @brief Sets whether a player's remote is connected, for the next update
 *
 * @param player Player index
 * @param entry 1 when the remote is connected, 0 when it is missing
 */
void RPSportsLytRimoconEntry::SetEntry(int player, int entry) {
    mNextEntries[player] = entry;
}

/**
 * @brief Starts the closing animation
 */
void RPSportsLytRimoconEntry::StartOut() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_rimoEntry_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InScene], pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_OutScene], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutScene], pPane, false);
    mpAnms[EAnm_OutScene]->play();
}

/**
 * @brief Tests whether the opening or the closing animation is playing
 */
bool RPSportsLytRimoconEntry::IsPlayingScene() const {
    if (mpAnms[EAnm_InScene]->isPlaying() ||
        mpAnms[EAnm_OutScene]->isPlaying()) {
        return true;
    }

    return false;
}

/**
 * @brief Changes the state of a button and starts its animation
 * @details Does nothing when the button already has the state.
 *
 * @param button Button index
 * @param state New state (not EButtonState_None)
 */
void RPSportsLytRimoconEntry::SetButtonState(int button, int state) {
    if (button >= 0 && button < BUTTON_MAX && state != mButtonStates[button]) {
        mButtonStates[button] = state;

        nw4r::lyt::Pane* pPane = NULL;
        if (mIsFourPlayer) {
            const char* names[BUTTON_MAX] = {"P_button_00", "P_button_01",
                                             "P_button_02", "P_button_03",
                                             "P_button_06", "P_button_07"};
            pPane = mpLayout->findPane(names[button]);
        } else {
            const char* names[BUTTON_MAX] = {"P_button_04", "P_button_05",
                                             NULL,          NULL,
                                             "P_button_06", "P_button_07"};
            if (names[button] != NULL) {
                pPane = mpLayout->findPane(names[button]);
            }
        }

        if (pPane != NULL) {
            // The highlight runs forwards for "on" and backwards for "off"
            int anms[3];
            anms[0] = EAnm_ActiveButton + button;
            anms[1] = EAnm_ActiveButton + button;
            anms[2] = EAnm_PushButton + button;

            RPSysLayout::unbindAnmObjToPane(mpAnms[anms[0]], pPane);
            RPSysLayout::unbindAnmObjToPane(mpAnms[anms[1]], pPane);
            RPSysLayout::unbindAnmObjToPane(mpAnms[anms[2]], pPane);
            RPSysLayout::forceBindAnmObjToPane(mpAnms[anms[state]], pPane);

            if (state < EButtonState_Push) {
                mpAnms[anms[state]]->play(-1);

                if (state == EButtonState_Off) {
                    mpAnms[anms[state]]->setRate(-1.0f);
                } else if (state == EButtonState_On) {
                    mpAnms[anms[state]]->setRate(1.0f);
                }
            } else {
                mpAnms[anms[state]]->play();
            }
        }
    }
}

/**
 * @brief Tests whether a point is inside a button
 * @details A button that this version does not have contains no point.
 *
 * @param button Button index
 * @param rPos Point to test
 */
bool RPSportsLytRimoconEntry::IsInsideButton(int button,
                                             const EGG::Vector2f& rPos) {
    if (button >= 0 && button < BUTTON_MAX) {
        nw4r::lyt::Pane* pPane = NULL;
        if (mIsFourPlayer) {
            const char* names[BUTTON_MAX] = {"B_button_00", "B_button_01",
                                             "B_button_02", "B_button_03",
                                             "B_button_06", "B_button_07"};
            if (names[button] != NULL) {
                pPane = mpLayout->findPane(names[button]);
            }
        } else {
            const char* names[BUTTON_MAX] = {"B_button_04", "B_button_05",
                                             NULL,          NULL,
                                             "B_button_06", "B_button_07"};
            if (names[button] != NULL) {
                pPane = mpLayout->findPane(names[button]);
            }
        }

        if (pPane != NULL) {
            return mpLayout->isInsideBounding(
                RPSysLayout::castToBounding(pPane), rPos);
        }
    }

    return false;
}

/**
 * @brief Gets the pane with the touch area of a button
 *
 * @param button Button index
 * @return Pane, or NULL when this version does not have the button
 */
nw4r::lyt::Pane* RPSportsLytRimoconEntry::GetButtonPane(int button) {
    nw4r::lyt::Pane* pPane = NULL;

    if (button >= 0 && button < BUTTON_MAX) {
        if (mIsFourPlayer) {
            const char* names[BUTTON_MAX] = {"B_button_00", "B_button_01",
                                             "B_button_02", "B_button_03",
                                             "B_button_06", "B_button_07"};
            if (names[button] != NULL) {
                pPane = mpLayout->findPane(names[button]);
            }
        } else {
            const char* names[BUTTON_MAX] = {"B_button_04", "B_button_05",
                                             NULL,          NULL,
                                             "B_button_06", "B_button_07"};
            if (names[button] != NULL) {
                pPane = mpLayout->findPane(names[button]);
            }
        }
    }

    return pPane;
}

/**
 * @brief Tests whether no press animation is playing
 */
bool RPSportsLytRimoconEntry::IsFinishedPush() const {
    for (int i = EAnm_PushButton; i < EAnm_PushButton + BUTTON_MAX; i++) {
        if (mpAnms[i]->isPlaying()) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Darkens the registration button
 * @details The manager calls it in each frame while no more remotes can be
 * added. The first call starts the animation, the later ones continue it.
 */
void RPSportsLytRimoconEntry::DisableEntryButton() {
    mButtonStates[EButton_Entry] = EButtonState_Off;

    nw4r::lyt::Pane* pPane = mpLayout->findPane("P_button_06");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_ActiveButton + EButton_Entry],
                                    pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_PushButton + EButton_Entry],
                                    pPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_OnOffButton], pPane);
    RPSysLayout::forceBindAnmObjToPane(mpAnms[EAnm_OnOffButton], pPane);

    if (mpAnms[EAnm_OnOffButton]->getFrame() > 0.0f) {
        mpAnms[EAnm_OnOffButton]->play(-1);
    } else {
        mpAnms[EAnm_OnOffButton]->play();
    }
}

/**
 * @brief Slides the registration panel in or out
 * @details The panel comes from the right and takes the place of the player
 * buttons, which leave to the left.
 *
 * @param in Whether to slide the panel in
 */
void RPSportsLytRimoconEntry::StartEntryPanel(bool in) {
    ResetEntryPanel();

    if (in) {
        mpAnms[EAnm_InOutScene2]->play();
        mpAnms[EAnm_InOutScene2]->setRate(1.0f);
        mpAnms[EAnm_InOutRimoOn]->play();
        mpAnms[EAnm_InOutRimoOn]->setRate(1.0f);
    } else {
        mpAnms[EAnm_InOutScene2]->playFromEnd();
        mpAnms[EAnm_InOutScene2]->setRate(-1.0f);
        mpAnms[EAnm_InOutRimoOn]->playFromEnd();
        mpAnms[EAnm_InOutRimoOn]->setRate(-1.0f);
    }
}

/**
 * @brief Tests whether the registration panel is sliding
 */
bool RPSportsLytRimoconEntry::IsPlayingEntryPanel() const {
    for (int i = EAnm_InOutScene2; i < EAnm_InOutScene2 + 1; i++) {
        if (mpAnms[i]->isPlaying()) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Binds the animations of the registration panel and closes it
 */
void RPSportsLytRimoconEntry::ResetEntryPanel() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane("N_playerBg_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InOutScene2], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InOutScene2], pPane);

    pPane = mpLayout->findPane("N_rimoconBg_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InOutScene2], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InOutScene2], pPane);

    pPane = mpLayout->findPane("N_scene2_00");
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InOutRimoOn], pPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InOutRimoOn], pPane);

    mpAnms[EAnm_InOutScene2]->play();
    mpAnms[EAnm_InOutScene2]->stop();
    mpAnms[EAnm_InOutRimoOn]->play();
    mpAnms[EAnm_InOutRimoOn]->stop();
}

/**
 * @brief Shows whether a remote is connected on the small remotes above the
 * registration button
 *
 * @param player Player index
 * @param entry 1 when the remote is connected, 0 when it is missing
 */
void RPSportsLytRimoconEntry::UpdateMiniRimocon(int player, int entry) {
    nw4r::lyt::Pane* pPane = NULL;

    if (mIsFourPlayer) {
        const char* names[PLAYER_MAX] = {"P_rimo_00", "P_rimo_01", "P_rimo_02",
                                         "P_rimo_03"};
        pPane = mpLayout->findPane(names[player]);
    } else {
        const char* names[PLAYER_MAX] = {"P_rimo_04", "P_rimo_05", NULL, NULL};
        if (names[player] != NULL) {
            pPane = mpLayout->findPane(names[player]);
        }
    }

    if (pPane != NULL) {
        int anms[2];
        anms[0] = EAnm_OffRimocon + player;
        anms[1] = EAnm_OnRimocon + player;

        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[0]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[1]], pPane);
        RPSysLayout::forceBindAnmObjToPane(mpAnms[anms[entry]], pPane);
        mpAnms[anms[entry]]->play();
    }
}

/**
 * @brief Shows whether a remote is connected on the registration panel
 *
 * @param player Player index
 * @param entry 1 when the remote is connected, 0 when it is missing
 */
void RPSportsLytRimoconEntry::UpdateEntryRimocon(int player, int entry) {
    // Get the lamp that is lit on the remote
    int channel = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                      ->getNthController(player)
                      ->getChannelID();
    if (channel < 0) {
        channel = 0;
    }

    nw4r::lyt::Pane* pPane = NULL;
    nw4r::lyt::Pane* pLamps[LAMP_MAX] = {NULL, NULL, NULL, NULL};

    // Find the remote and its lamps
    if (mIsFourPlayer) {
        const char* names[PLAYER_MAX] = {"P_rimocon_00", "P_rimocon_01",
                                         "P_rimocon_02", "P_rimocon_03"};
        pPane = mpLayout->findPane(names[player]);

        const char* lampNames[PLAYER_MAX][LAMP_MAX] = {
            {"P_lamp_00", "P_lamp_01", "P_lamp_02", "P_lamp_03"},
            {"P_lamp_04", "P_lamp_05", "P_lamp_06", "P_lamp_07"},
            {"P_lamp_08", "P_lamp_09", "P_lamp_10", "P_lamp_11"},
            {"P_lamp_12", "P_lamp_13", "P_lamp_14", "P_lamp_15"},
        };
        for (int i = 0; i < LAMP_MAX; i++) {
            pLamps[i] = mpLayout->findPane(lampNames[player][i]);
        }
    } else {
        const char* names[PLAYER_MAX] = {"P_rimocon_04", "P_rimocon_05", NULL,
                                         NULL};
        if (names[player] != NULL) {
            pPane = mpLayout->findPane(names[player]);
        }

        const char* lampNames[PLAYER_MAX][LAMP_MAX] = {
            {"P_lamp_16", "P_lamp_17", "P_lamp_18", "P_lamp_19"},
            {"P_lamp_20", "P_lamp_21", "P_lamp_22", "P_lamp_23"},
            {NULL, NULL, NULL, NULL},
            {NULL, NULL, NULL, NULL},
        };
        if (lampNames[player][0] != NULL) {
            for (int i = 0; i < LAMP_MAX; i++) {
                pLamps[i] = mpLayout->findPane(lampNames[player][i]);
            }
        }
    }

    if (pPane != NULL) {
        // Light up the remote, or blink its buttons 1 and 2
        int anms[2];
        anms[0] = EAnm_LoopRimoOff + player;
        anms[1] = EAnm_OffOnRimo + player;

        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[0]], pPane);
        RPSysLayout::unbindAnmObjToPane(mpAnms[anms[1]], pPane);
        RPSysLayout::forceBindAnmObjToPane(mpAnms[anms[entry]], pPane);
        mpAnms[anms[entry]]->play();
    }

    // Turn on the lamp of a connected remote. A missing one has no lamp on.
    if (pLamps[0] != NULL) {
        const int lampAnm = EAnm_OffOnLamp + player * LAMP_MAX;

        for (int i = 0; i < LAMP_MAX; i++) {
            RPSysLayout::unbindAnmObjToPane(mpAnms[lampAnm + i], pLamps[i]);
            RPSysLayout::forceBindAnmObjToPane(mpAnms[lampAnm + i], pLamps[i]);
        }

        if (entry == 1) {
            mpAnms[lampAnm + channel]->play();
        } else {
            for (int i = 0; i < LAMP_MAX; i++) {
                mpAnms[lampAnm + i]->play();
                mpAnms[lampAnm + i]->stop();
            }
        }
    }
}
