#ifndef RP_SPORTS_COMMON_LYT_HAND_SELECT_H
#define RP_SPORTS_COMMON_LYT_HAND_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLayoutButtonMgr;
class RPSportsLytMenuFrame;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;
class RPUtlLytButton;
namespace EGG {
class Archive;
}
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Asks which hand the player uses in each sport
 * (playerSelect_01.brlyt)
 * @details RPSysPlayerSelectScene creates the only instance and starts it for
 * each player, after the choice of a Mii. It gives the saved hands to SetHand
 * and reads the new ones with GetHand.
 *
 * The screen is a table with an "L" and an "R" button in each row, and an OK
 * button below it. The player moves with the pointer or with the +Control Pad.
 * The last one used counts (mIsPad). The back button belongs to
 * RPSportsLytMenuFrame.
 */
class RPSportsLytHandSelect {
public:
    /**
     * @brief Rows of the table. Baseball has two
     */
    enum ERow {
        ERow_Tennis,
        ERow_BaseThrow,
        ERow_BaseHit,
        ERow_Bowling,
        ERow_Golf,
        ERow_Boxing,

        ERow_Max //!< Also stands for the OK button
    };

    /**
     * @brief Sports whose rows can be used
     */
    enum ESport {
        ESport_Tennis,
        ESport_Baseball,
        ESport_Bowling,
        ESport_Golf,
        ESport_Boxing,

        ESport_Max,
        ESport_All = ESport_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();

    static RPSportsLytHandSelect* GetInstance() {
        return spInstance;
    }

    RPSportsLytHandSelect() {}
    virtual ~RPSportsLytHandSelect(); // at 0x8

    virtual void Init();                                  // at 0xC
    virtual void Reset(RPSportsLytMenuFrame* pMenuFrame); // at 0x10
    virtual void Calc();                                  // at 0x14
    virtual void Draw();                                  // at 0x18
    virtual void Exit();                                  // at 0x1C

    void Load(EGG::Archive* pArchive, EGG::Archive* pCommonArchive);
    void DrawCursor();

    bool IsEnd() const;
    bool IsBack() const;

    void Start();

    void SetHand(int row, u32 hand);
    bool GetHand(int row) const;
    void SetPlayer(int controller, int player);

    /**
     * @brief Sets the sport whose rows can be used
     * @details The scene passes ESport_All every time.
     *
     * @param sport Sport (see ESport)
     */
    void SetSport(int sport) {
        mSport = sport;
    }

private:
    //! Columns of the table: left hand, right hand
    static const int COLUMN_MAX = 2;
    static const int LR_BUTTON_MAX = ERow_Max * COLUMN_MAX;

    /**
     * @brief Buttons
     * @details The first ones are the table: 2 * row for the left hand, and one
     * more for the right hand.
     */
    enum EButton {
        EButton_None = -1,
        EButton_Ok = LR_BUTTON_MAX,

        EButton_Max
    };

    /**
     * @brief State of the screen
     */
    enum EState {
        EState_In,     //!< Appearing
        EState_Select, //!< Accepting input
        EState_Back,   //!< Back button was pushed
        EState_End,    //!< Confirmed or hidden
    };

    /**
     * @brief Steps of EState_Select
     */
    enum ESelect {
        ESelect_Input = 0,       //!< Accepting input
        ESelect_Back = 2,        //!< Waiting for the back button
        ESelect_PushPointer = 4, //!< Hand was pushed with the pointer
        ESelect_PushPad = 5,     //!< Hand was pushed with the +Control Pad
        ESelect_PushOk = 6,      //!< OK button was pushed
    };

    /**
     * @brief Whether the pointer is on the back button (mBackCursorState)
     */
    enum EBackCursor {
        EBackCursor_On = 0,
        EBackCursor_Off = 2,
    };

    /**
     * @brief Animations of RPUtlLytButton
     * @details The "Other" ones are for the hand that is not chosen. The rest
     * are for the chosen hand, the OK button and the bars. "On" and "Off" tell
     * whether the button is selected.
     */
    enum EAnm {
        EAnm_Disabled = 0, //!< The sport is not played
        EAnm_ActiveOn = 1,
        EAnm_ActiveOff = 2,
        EAnm_Push = 3,
        EAnm_OtherOn = 5,
        EAnm_OtherOff = 6,
        EAnm_OtherPush = 7,
    };

private:
    void CalcState() DECOMP_DONT_INLINE;
    void CalcSelect() DECOMP_DONT_INLINE;
    void Select(int button);
    void ResetButtons();
    void ResetIn() DECOMP_DONT_INLINE;
    void CreateButtons(RPSysLayout* pLayout);
    void SetupButtons(RPSysLayout* pLayout);
    void SetupSport() DECOMP_DONT_INLINE;
    void SetupMessages();
    int GetPointedButton(EGG::Vector2f pos);
    int CheckButton(int button) const DECOMP_DONT_INLINE;
    int CalcPad(int button);
    int MoveRow(int row, int prevRow) const DECOMP_DONT_INLINE;
    int CheckRow(int row) const DECOMP_DONT_INLINE;
    void ClearPointer();
    bool CalcPointer() DECOMP_DONT_INLINE;
    void PlayCursorSe(int button, EGG::Vector2f pos);
    EGG::Vector2f Normalize(EGG::Vector2f pos) const DECOMP_DONT_INLINE;

    /**
     * @brief Selects nothing, and lets the +Control Pad begin at the OK button
     */
    void ClearSelection() {
        mPadButton = EButton_Ok;
        mCurrentButton = EButton_None;
        mLastButton = EButton_Ok;
        mIsPointerValid = false;
        mIsPad = true;
    }

    /**
     * @brief Stores the selected button, after Select showed it
     */
    void SetCurrent(int button) {
        mCurrentButton = button;
        if (button != EButton_None) {
            mLastButton = button;
        }
    }

    /**
     * @brief Gets the animation that ends the highlight of a button
     */
    int GetOffAnm(int button) const {
        int anm;
        if (button >= LR_BUTTON_MAX) {
            anm = EAnm_ActiveOff;
        } else {
            anm = EAnm_OtherOff;
            if (mHands[button] == true) {
                anm = EAnm_ActiveOff;
            }
        }
        return anm;
    }

    /**
     * @brief Gets the animation that highlights a button
     */
    int GetOnAnm(int button) const {
        int anm;
        if (button >= LR_BUTTON_MAX) {
            anm = EAnm_ActiveOn;
        } else {
            anm = EAnm_OtherOn;
            if (mHands[button] == true) {
                anm = EAnm_ActiveOn;
            }
        }
        return anm;
    }

    /**
     * @brief Gets the animation of a pushed button
     */
    int GetPushAnm(int button) const {
        int anm;
        if (button >= LR_BUTTON_MAX) {
            anm = EAnm_Push;
        } else {
            anm = EAnm_OtherPush;
            if (mHands[button] == true) {
                anm = EAnm_Push;
            }
        }
        return anm;
    }

    int GetNextButton(int button);
    void StartPush(int button);
    void DisableRow(int row);
    void PlayPushSe(const char* pName);

private:
    static RPSportsLytHandSelect* spInstance;

    int mState;                                       // at 0x4
    RPSysLytTextBox* mpButtonTextBoxes[EButton_Max];  // at 0x8
    //! Never used
    RPSysLytTextBox* mpTitleTextBoxes[LR_BUTTON_MAX]; // at 0x3C
    //! Step of EState_Select (see ESelect)
    int mSelectState;                                 // at 0x6C
    RPSportsLayoutButtonMgr* mpButtonMgr;             // at 0x70
    RPUtlLytButton* mpButtons[EButton_Max];           // at 0x74
    RPSportsLayoutButtonMgr* mpBarMgr;                // at 0xA8
    //! Bars behind the rows
    RPUtlLytButton* mpBars[ERow_Max];                 // at 0xAC
    //! Pane of each row, then the one around both Baseball rows
    nw4r::lyt::Pane* mpRowPanes[ERow_Max + 1];        // at 0xC4
    //! Animations that grey out a sport
    RPSysLytAnmObj* mpSportAnms[ESport_Max];          // at 0xE0
    //! Frames left
    int mTimer;                                       // at 0xF4
    //! Last selected button, never EButton_None
    int mLastButton;                                  // at 0xF8
    //! Button selected with the +Control Pad
    int mPadButton;                                   // at 0xFC
    //! Selected button, or EButton_None
    int mCurrentButton;                               // at 0x100
    //! Never read
    bool mIsPointerValid;                             // at 0x104
    //! Whether the +Control Pad selects, not the pointer
    bool mIsPad;                                      // at 0x105
    //! See EBackCursor
    int mBackCursorState;                             // at 0x108
    //! False until the first cursor sound, which is skipped
    bool mIsCursorSe;                                 // at 0x10C
    //! Target of the cursors
    nw4r::lyt::Pane* mpBoundingPane;                  // at 0x110
    nw4r::lyt::Pane* mpRootPane;                      // at 0x114
    EGG::Vector2f mPointerPos;                        // at 0x118
    u8 _120[0x128 - 0x120];                           // at 0x120
    RPSysLayout* mpLayout;                            // at 0x128
    //! Has the back button
    RPSportsLytMenuFrame* mpMenuFrame;                // at 0x12C
    RPSysLytAnmObj* mpInAnm;                          // at 0x130
    //! Shown while the +Control Pad selects
    RPUtlLytFrameCursor mFrameCursor;                 // at 0x134
    //! Shown around the selected "L" or "R"
    RPUtlLytFrameCursorCircle mCircleCursor;          // at 0x38C
    RPSysMessage* mpMessage;                          // at 0x5DC
    RPSysLytResAccessor* mpAccessor;                  // at 0x5E0
    //! Whether each button of the table is the chosen one of its row
    bool mHands[LR_BUTTON_MAX];                       // at 0x5E4
    int mSport;                                       // at 0x5F0
    int mController;                                  // at 0x5F4
    int mPlayer;                                      // at 0x5F8
    //! Pointer position from -1 to 1, the last valid one
    EGG::Vector2f mNormalizedPos;                     // at 0x5FC
    //! Column of the +Control Pad
    int mColumn;                                      // at 0x604
    //! Set to 2, never read
    int unk608;                                       // at 0x608
    //! False while only the first selection (OK) was made
    bool mIsMoved;                                    // at 0x60C
};

//! @}

#endif
