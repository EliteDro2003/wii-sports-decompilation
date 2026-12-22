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
 */
class RPSportsLytHandSelect {
public:
    //! Rows of the button table. Baseball has one for throwing, one for hitting
    enum ERow {
        ERow_Tennis,
        ERow_BaseThrow,
        ERow_BaseHit,
        ERow_Bowling,
        ERow_Golf,
        ERow_Boxing,

        ERow_Max
    };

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
    /**
     * @brief Creates the instance
     */
    static void CreateInstance();

    /**
     * @brief Destroys the instance
     */
    static void DestroyInstance();

    /**
     * @brief Accesses the instance
     */
    static RPSportsLytHandSelect* GetInstance() {
        return spInstance;
    }

    RPSportsLytHandSelect() {}
    virtual ~RPSportsLytHandSelect(); // at 0x8

    /**
     * @brief Creates the resource accessor
     */
    virtual void Init(); // at 0xC

    /**
     * @brief Hides the layout
     *
     * @param pMenuFrame Menu frame that owns the back button
     */
    virtual void Reset(RPSportsLytMenuFrame* pMenuFrame); // at 0x10

    /**
     * @brief Updates the state and the layout
     */
    virtual void Calc(); // at 0x14

    /**
     * @brief Draws the layout
     */
    virtual void Draw(); // at 0x18

    /**
     * @brief Does nothing
     */
    virtual void Exit(); // at 0x1C

    /**
     * @brief Loads the layout, its animations and the messages
     *
     * @param pArchive Layout archive
     * @param pCommonArchive Archive of the frame cursors
     */
    void Load(EGG::Archive* pArchive, EGG::Archive* pCommonArchive);

    /**
     * @brief Draws the frame cursors
     */
    void DrawCursor();

    /**
     * @brief Tests whether the choice was confirmed
     */
    bool IsEnd() const;

    /**
     * @brief Tests whether the back button was pushed
     */
    bool IsBack() const;

    /**
     * @brief Shows the layout
     */
    void Start();

    /**
     * @brief Chooses the hand of a row
     *
     * @param row Row index
     * @param isLeft Whether the left column is chosen
     */
    void SetHand(int row, bool isLeft);

    /**
     * @brief Tests whether the left column of a row is chosen
     *
     * @param row Row index
     */
    bool GetHand(int row) const;

    /**
     * @brief Sets who chooses
     *
     * @param controller Controller index
     * @param player Player index
     */
    void SetPlayer(int controller, int player);

    /**
     * @brief Sets the sport whose rows are shown
     *
     * @param sport Sport
     */
    void SetSport(int sport) {
        mSport = sport;
    }

private:
    static const int COLUMN_MAX = 2;
    static const int LR_BUTTON_MAX = ERow_Max * COLUMN_MAX;

    enum EButton {
        EButton_None = -1,
        EButton_Ok = LR_BUTTON_MAX,

        EButton_Max
    };

    enum EState {
        EState_In,     //!< Appearing
        EState_Select, //!< Accepting input
        EState_Back,   //!< Back button was pushed
        EState_End,    //!< Confirmed or hidden
    };

    enum ESelect {
        ESelect_Input = 0,       //!< Accepting input
        ESelect_Back = 2,        //!< Waiting for the back button
        ESelect_PushPointer = 4, //!< Hand was pushed with the pointer
        ESelect_PushPad = 5,     //!< Hand was pushed with the +Control Pad
        ESelect_PushOk = 6,      //!< OK button was pushed
    };

    //! Animations of RPUtlLytButton
    enum EAnm {
        EAnm_ActiveNone = 0,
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

    void ClearSelection() {
        mPadButton = EButton_Ok;
        mCurrentButton = EButton_None;
        mLastButton = EButton_Ok;
        mIsPointerValid = false;
        mIsPad = true;
    }

    void SetCurrent(int button) {
        mCurrentButton = button;
        if (button != EButton_None) {
            mLastButton = button;
        }
    }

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

    int mState;                                     // at 0x4
    RPSysLytTextBox* mpButtonTextBoxes[EButton_Max]; // at 0x8
    RPSysLytTextBox* mpTitleTextBoxes[LR_BUTTON_MAX]; // at 0x3C
    int mSelectState;                               // at 0x6C
    RPSportsLayoutButtonMgr* mpButtonMgr;           // at 0x70
    RPUtlLytButton* mpButtons[EButton_Max];         // at 0x74
    RPSportsLayoutButtonMgr* mpBarMgr;              // at 0xA8
    RPUtlLytButton* mpBars[ERow_Max];               // at 0xAC
    nw4r::lyt::Pane* mpRowPanes[ERow_Max + 1];      // at 0xC4
    RPSysLytAnmObj* mpSportAnms[ESport_Max];        // at 0xE0
    int mTimer;                                     // at 0xF4
    int mLastButton;                                // at 0xF8
    int mPadButton;                                 // at 0xFC
    int mCurrentButton;                             // at 0x100
    bool mIsPointerValid;                           // at 0x104
    bool mIsPad;                                    // at 0x105
    int mBackCursorState;                           // at 0x108
    bool mIsCursorSe;                               // at 0x10C
    nw4r::lyt::Pane* mpBoundingPane;                // at 0x110
    nw4r::lyt::Pane* mpRootPane;                    // at 0x114
    EGG::Vector2f mPointerPos;                      // at 0x118
    u8 _120[0x128 - 0x120];
    RPSysLayout* mpLayout;                   // at 0x128
    RPSportsLytMenuFrame* mpMenuFrame;       // at 0x12C
    RPSysLytAnmObj* mpInAnm;                 // at 0x130
    RPUtlLytFrameCursor mFrameCursor;        // at 0x134
    RPUtlLytFrameCursorCircle mCircleCursor; // at 0x38C
    RPSysMessage* mpMessage;                 // at 0x5DC
    RPSysLytResAccessor* mpAccessor;         // at 0x5E0
    bool mHands[LR_BUTTON_MAX];              // at 0x5E4
    int mSport;                              // at 0x5F0
    int mController;                         // at 0x5F4
    int mPlayer;                             // at 0x5F8
    EGG::Vector2f mNormalizedPos;         // at 0x5FC
    int mColumn;                             // at 0x604
    int unk608;                              // at 0x608
    bool mIsMoved;                           // at 0x60C
};

//! @}

#endif
