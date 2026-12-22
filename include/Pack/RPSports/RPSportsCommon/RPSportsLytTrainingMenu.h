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
 * @details RPSportsTrainingMenuScene owns it. The vtable has no destructor
 * and the constructor is inline (it only stores the vtable and constructs the
 * cursor).
 */
class RPSportsLytTrainingMenu {
public:
    //! Number of sports (rows)
    static const int SPORT_NUM = 5;
    //! Number of games per sport (columns)
    static const int GAME_NUM = 3;
    //! Number of games
    static const int BUTTON_NUM = SPORT_NUM * GAME_NUM;

    enum EState {
        EState_Back = 1,    //!< The back button was chosen
        EState_Select = 2,  //!< Choosing a game
        EState_Decided = 3, //!< A game was chosen
    };

    enum EButtonState {
        EButtonState_Select = 1,     //!< Waiting for input
        EButtonState_Back = 2,       //!< Closing the screen
        EButtonState_WaitOpen = 3,   //!< Before the game open animation
        EButtonState_Open = 4,       //!< Playing the game open animation
        EButtonState_WaitSelect = 5, //!< Short delay before input
        EButtonState_Decide = 6,     //!< Playing the button push animation
    };

public:
    virtual void Create();  // at 0x8
    virtual void VF_0xC();  // at 0xC
    virtual void Reset();   // at 0x10
    virtual void Calc();    // at 0x14
    virtual void Draw();    // at 0x18
    virtual void VF_0x1C(); // at 0x1C

    /**
     * @brief Loads the layout, animations, messages and effects
     *
     * @param pLocal Archive that holds training.arc
     * @param pStaticLocal Archive for the cursor
     * @param pCommon Archive that holds the effects
     */
    void Load(EGG::Archive* pLocal, EGG::Archive* pStaticLocal,
              EGG::Archive* pCommon);

    /**
     * @brief Finds the games to show as open and starts saving that
     *
     * @return Whether the save has started
     */
    bool UpdateGameOpen();

    /**
     * @brief Shows the screen for the first time
     */
    void Start();

    /**
     * @brief Hides the screen while the explanation is shown
     */
    void Hide();

    /**
     * @brief Shows the screen again when returning from the explanation
     */
    void Show();

    /**
     * @brief Tests whether the back button was chosen
     */
    bool IsBack() const;

    /**
     * @brief Tests whether a game was chosen
     */
    bool IsDecided() const;

    /**
     * @brief Moves the whole screen
     *
     * @param pos Root pane position
     */
    void SetPos(nw4r::math::VEC2 pos);

    /**
     * @brief Handles the pointer and buttons
     */
    void CalcInput();

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

    int GetSelect() const {
        return mSelect;
    }

    void DrawCursor() {
        mCursor.Draw();
    }

private:
    void InitSelect();
    void SetupTexts();

    /**
     * @brief Prepares the pointer and D-pad state for a new selection
     */
    void ResetInput() {
        mIsPointerValid = false;
        mIsKeyMode = true;
        mFocus = -1;
        mKeyFocus = mSelect;
        mPointed = 2;
        mIsFocusSePlayed = false;
    }

    /**
     * @brief Plays a sound at the pointer or at the key cursor
     */
    void PlayCursorSe(const char* pName);

    /**
     * @brief Presses a game button
     */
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
    int mState;                                  // at 0x4
    int mPointed;                                // at 0x8
    RPSysLytTextBox* mpSportText[SPORT_NUM];     // at 0xC
    int mButtonState;                            // at 0x20
    RPSportsLayoutButtonMgr* mpButtonMgr;        // at 0x24
    RPUtlLytButton* mpButtons[BUTTON_NUM];       // at 0x28
    RPSportsLayoutButtonMgr* mpSportButtonMgr;   // at 0x64
    RPUtlLytButton* mpSportButtons[SPORT_NUM];   // at 0x68
    RPSportsLayoutButtonMgr* mpOpenButtonMgr;    // at 0x7C
    RPUtlLytButton* mpOpenButton;                // at 0x80
    int mTimer;                                  // at 0x84
    int mSelect;                                 // at 0x88
    u8 _8C[0x90 - 0x8C];                         // at 0x8C
    int mKeyFocus;                               // at 0x90
    int mFocus;                                  // at 0x94
    bool mIsPointerValid;                        // at 0x98
    bool mIsKeyMode;                             // at 0x99
    bool mIsFocusSePlayed;                       // at 0x9A
    int mFrameTimer;                             // at 0x9C
    nw4r::lyt::Pane* mpFocusPane;                // at 0xA0
    nw4r::lyt::Pane* mpRootPane;                 // at 0xA4
    EGG::Vector2f mPointerPos;                   // at 0xA8
    nw4r::math::VEC2 mPointerRatio;              // at 0xB0
    u8 _B8[0xBC - 0xB8];                         // at 0xB8
    RPSysLayout* mpLayout;                       // at 0xBC
    RPSportsLytMenuFrame* mpMenuFrame;           // at 0xC0
    RPSysLytAnmObj* mpInFrameAnm;                // at 0xC4
    RPUtlLytFrameCursor mCursor;                 // at 0xC8
    RPSysLytResAccessor* mpResAccessor;          // at 0x320
    RPSysMessage* mpCommonMessage;               // at 0x324
    RPSysMessage* mpSportsMessage;               // at 0x328
    bool mIsOpen[BUTTON_NUM];                    // at 0x32C
    int mNewGame;                                // at 0x33C
    RPSysSaveDataMgr* mpSaveDataMgr;             // at 0x340
    RPSysEffect* mpOpenEffect;                   // at 0x344
};

//! @}

#endif
