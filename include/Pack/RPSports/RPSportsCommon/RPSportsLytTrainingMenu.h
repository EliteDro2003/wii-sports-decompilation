#ifndef RP_SPORTS_COMMON_LYT_TRAINING_MENU_H
#define RP_SPORTS_COMMON_LYT_TRAINING_MENU_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLayoutButtonMgr;
class RPSportsLytMenuFrame;
class RPSysEffect;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;
class RPSysSaveDataMgr;
class RPUtlLytButton;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Training game select screen (training_00.brlyt)
 * @details RPSportsTrainingMenuScene owns it, calls CalcInput while the player
 * chooses, and slides the screen out when the explanation of a game comes in.
 *
 * The screen has a column of three games for each sport, in the order tennis,
 * baseball, bowling, golf, boxing. A game number is sport * GAME_NUM + game,
 * also in the save data. The first game of a sport is always open. A cover
 * hides the others until the game before was played. When a game has just
 * opened, the screen first plays the animation that removes its cover.
 *
 * The player chooses with the pointer or the D-pad. The D-pad works while the
 * pointer is on nothing, and then the frame cursor marks the game.
 *
 * The vtable has no destructor and the constructor is inline (it only stores
 * the vtable and constructs the cursor).
 */
class RPSportsLytTrainingMenu {
public:
    //! Number of sports (columns)
    static const int SPORT_NUM = 5;
    //! Number of games per sport (rows)
    static const int GAME_NUM = 3;
    //! Number of games
    static const int BUTTON_NUM = SPORT_NUM * GAME_NUM;

    enum EState {
        EState_Back = 1,    //!< The back button was chosen
        EState_Select = 2,  //!< Choosing a game
        EState_Decided = 3, //!< A game was chosen
    };

    /**
     * @brief Steps while the state is EState_Select
     */
    enum EButtonState {
        EButtonState_None = 0,       //!< Before Start
        EButtonState_Select = 1,     //!< Waiting for input
        EButtonState_Back = 2,       //!< The back button plays its animation
        EButtonState_WaitOpen = 3,   //!< Waiting to remove a cover
        EButtonState_Open = 4,       //!< Removing the cover of a new game
        EButtonState_WaitSelect = 5, //!< Waiting to accept input
        EButtonState_Decide = 6,     //!< Playing the button push animation
    };

public:
    virtual void Create();  // at 0x8
    // Empty, and no call is known
    virtual void VF_0xC();  // at 0xC
    virtual void Reset();   // at 0x10
    virtual void Calc();    // at 0x14
    virtual void Draw();    // at 0x18
    // Empty, and no call is known
    virtual void VF_0x1C(); // at 0x1C

    void Load(EGG::Archive* pLocal, EGG::Archive* pStaticLocal,
              EGG::Archive* pCommon);

    bool UpdateGameOpen();
    void Start();
    void Hide();
    void Show();

    bool IsBack() const;
    bool IsDecided() const;
    void SetPos(nw4r::math::VEC2 pos);
    void CalcInput();

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

    /**
     * @brief Gets the number of the chosen game
     */
    int GetSelect() const {
        return mSelect;
    }

    void DrawCursor() {
        mCursor.Draw();
    }

private:
    /**
     * @brief Animations of the buttons (see RPUtlLytButton)
     * @details RPUtlLytButton plays the two unfocus animations backwards.
     */
    enum EButtonAnm {
        EButtonAnm_Focus = 1,
        EButtonAnm_Unfocus = 2,
        EButtonAnm_Push = 3,

        // Games that are not open yet
        EButtonAnm_FocusClosed = 5,
        EButtonAnm_UnfocusClosed = 6,
        EButtonAnm_PushClosed = 7,

        //! The only animation of mpOpenButton: it removes the cover
        EButtonAnm_Open = 1,
    };

    /**
     * @brief What the pointer is on
     */
    enum EPointed {
        EPointed_Back = 0,  //!< The back button
        EPointed_Other = 2, //!< A game or nothing
    };

    void InitSelect();
    void SetupTexts();

    /**
     * @brief Prepares the pointer and D-pad state for a new selection
     * @details It starts with the D-pad, on the last selected game.
     */
    void ResetInput() {
        mIsPointerValid = false;
        mIsKeyMode = true;
        mFocus = -1;
        mKeyFocus = mSelect;
        mPointed = EPointed_Other;
        mIsFocusSePlayed = false;
    }

    void PlayCursorSe(const char* pName);
    void StartDecide(int idx);

    static bool IsSameSport(s32 idx1, s32 idx2);

    bool UpdatePointer() DECOMP_DONT_INLINE;
    void ClearPointerPos();
    EGG::Vector2f ToScreenRatio(nw4r::math::VEC2 pos);
    int GetButtonAt(nw4r::math::VEC2 pos) DECOMP_DONT_INLINE;
    int CalcKey(int idx);
    void SetFocus(int idx);
    void CreateButtons(RPSysLayout* pLayout);
    void SetupButtons(RPSysLayout* pLayout);
    void SetupCovers();
    void PlayFocusSe(int idx, nw4r::math::VEC2 pos) DECOMP_DONT_INLINE;

private:
    int mState;                              // at 0x4, see EState
    int mPointed;                            // at 0x8, see EPointed
    RPSysLytTextBox* mpSportText[SPORT_NUM]; // at 0xC
    int mButtonState;                        // at 0x20, see EButtonState

    //! Games
    RPSportsLayoutButtonMgr* mpButtonMgr;  // at 0x24
    RPUtlLytButton* mpButtons[BUTTON_NUM]; // at 0x28
    //! Sport titles. They only light up, nobody can press them
    RPSportsLayoutButtonMgr* mpSportButtonMgr; // at 0x64
    RPUtlLytButton* mpSportButtons[SPORT_NUM]; // at 0x68
    //! Cover of the game that has just opened
    RPSportsLayoutButtonMgr* mpOpenButtonMgr; // at 0x7C
    RPUtlLytButton* mpOpenButton;             // at 0x80

    //! Frames left in some of the button states
    int mTimer; // at 0x84
    //! Last selected game
    int mSelect;         // at 0x88
    u8 _8C[0x90 - 0x8C]; // at 0x8C, not used
    //! Game selected with the D-pad
    int mKeyFocus; // at 0x90
    //! Highlighted game, or -1
    int mFocus; // at 0x94
    //! Set but never read
    bool mIsPointerValid; // at 0x98
    //! Whether the D-pad is in use
    bool mIsKeyMode; // at 0x99
    //! Set but never read
    bool mIsFocusSePlayed; // at 0x9A
    //! Frames until the menu frame slides in, -1 afterwards
    int mFrameTimer; // at 0x9C
    //! Target of the frame cursor
    nw4r::lyt::Pane* mpFocusPane; // at 0xA0
    nw4r::lyt::Pane* mpRootPane;  // at 0xA4
    //! Pointer position, far off the screen while it is not valid
    EGG::Vector2f mPointerPos; // at 0xA8
    //! The same from -1 to 1. It keeps the last valid position
    nw4r::math::VEC2 mPointerRatio;     // at 0xB0
    u8 _B8[0xBC - 0xB8];                // at 0xB8, not used
    RPSysLayout* mpLayout;              // at 0xBC
    RPSportsLytMenuFrame* mpMenuFrame;  // at 0xC0
    RPSysLytAnmObj* mpInFrameAnm;       // at 0xC4
    RPUtlLytFrameCursor mCursor;        // at 0xC8
    RPSysLytResAccessor* mpResAccessor; // at 0x320
    RPSysMessage* mpCommonMessage;      // at 0x324
    RPSysMessage* mpSportsMessage;      // at 0x328
    bool mIsOpen[BUTTON_NUM];           // at 0x32C
    //! Game that has just opened, or -1
    int mNewGame;                    // at 0x33C
    RPSysSaveDataMgr* mpSaveDataMgr; // at 0x340
    RPSysEffect* mpOpenEffect;       // at 0x344
};

//! @}

#endif
