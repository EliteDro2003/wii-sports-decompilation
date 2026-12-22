#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// TODO: RPSportsPlayerMgr singleton and its remote lookup

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

/**
 * @brief Creates the prompt
 *
 * @param pArchive Archive holding AButton.arc
 */
void RPSportsSkipAButton::Init(EGG::Archive* pArchive) {
    mpButton = new RPSportsLytAButton();
    mpButton->Init(pArchive, NULL);
}

/**
 * @brief Hides the prompt
 */
void RPSportsSkipAButton::Reset() {
    mpButton->Reset();
    mState = EState_Closed;
}

/**
 * @brief Checks the chosen players' buttons and updates the prompt
 */
void RPSportsSkipAButton::Calc() {
    if (mState == EState_In && mpButton->IsWait()) {
        mState = EState_Wait;
    }

    if (mState == EState_Wait) {
        bool pressed = false;
        u32 playerFlag = 0;

        for (int i = 0; i < PLAYER_MAX; i++) {
            if (mIsPlayer[i]) {
                s32 remote = RPSportsPlayerMgr::GetInstance()->GetChannel(i);
                const u32 flags[PLAYER_MAX] = {1 << 0, 1 << 1, 1 << 2, 1 << 3};

                if (mMode == EMode_All) {
                    playerFlag |= flags[remote];

                    if (EGG::CoreControllerMgr::instance()
                            ->getNthController(remote)
                            ->downTrigger(EGG::cCORE_BUTTON_A)) {
                        pressed = true;
                    }
                } else {
                    if (EGG::CoreControllerMgr::instance()
                            ->getNthController(remote)
                            ->downTrigger(EGG::cCORE_BUTTON_A)) {
                        pressed = true;
                        playerFlag |= flags[remote];
                    }
                }
            }
        }

        if (pressed) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("SE_TR_Common_Sports_DemoSkipButton",
                                          playerFlag);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote(
                    "SE_TR_Common_Sports_DemoSkipButton_TVSP", playerFlag);

            mpButton->Close();
            mState = EState_Out;
        }
    }

    if (mState == EState_Out && mpButton->IsClosed()) {
        mState = EState_Closed;
    }

    mpButton->Calc();
}

/**
 * @brief Draws the prompt
 */
void RPSportsSkipAButton::Draw() {
    mpButton->Draw();
}

/**
 * @brief Attaches the prompt to a pane and starts the in animation
 *
 * @param pParent New parent pane
 * @param mode Remote speaker mode (see EMode)
 * @param x Position relative to the parent
 * @param y Position relative to the parent
 */
void RPSportsSkipAButton::Open(nw4r::lyt::Pane* pParent, int mode, f32 x,
                               f32 y) {
    mpButton->Open(pParent, x, y);
    mMode = mode;
    mState = EState_In;
}

/**
 * @brief Tests whether a player pressed the button (or the prompt is already
 * hidden)
 */
bool RPSportsSkipAButton::IsPressed() const {
    return mState == EState_Closed || mState == EState_Out;
}

/**
 * @brief Tests whether the prompt is hidden
 */
bool RPSportsSkipAButton::IsClosed() const {
    return mState == EState_Closed;
}

/**
 * @brief Makes the prompt ignore every player
 */
void RPSportsSkipAButton::ClearPlayers() {
    for (int i = PLAYER_MAX - 1; i >= 0; i--) {
        mIsPlayer[i] = false;
    }
}

/**
 * @brief Makes the prompt react to the specified player
 *
 * @param player Player index (negative for all players)
 */
void RPSportsSkipAButton::AddPlayer(s32 player) {
    if (player < 0) {
        for (int i = PLAYER_MAX - 1; i >= 0; i--) {
            mIsPlayer[i] = true;
        }
    } else {
        mIsPlayer[player] = true;
    }
}

/**
 * @brief Shows or hides the prompt's root pane
 */
void RPSportsSkipAButton::SetVisible(bool visible) {
    mpButton->SetRootVisible(visible);
}
