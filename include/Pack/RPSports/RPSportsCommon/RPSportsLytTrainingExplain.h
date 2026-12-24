#ifndef RP_SPORTS_COMMON_TRAINING_EXPLAIN_LYT_H
#define RP_SPORTS_COMMON_TRAINING_EXPLAIN_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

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

// NOTE: Only the class name is official (from upstream's unit name). The other
// names are guesses.

/**
 * @brief Explanation screen shown before each training game (training_01.brlyt)
 * @details RPSportsTrainingMenuScene owns it. The screen shows the title of the
 * game, a comment and a picture. When the player has chosen a game, the scene
 * calls SetEvent and slides the screen in. Then it calls UpdateButton until
 * IsEnd (the game starts) or IsBack (the screen slides out again).
 *
 * RPSportsLytPhysicalExplain does the same for the Wii Fitness events, without
 * a way back. Here the back button belongs to the menu frame.
 */
class RPSportsLytTrainingExplain {
public:
    //! Number of games: 3 for each of the 5 sports
    static const int EVENT_MAX = 15;

    enum EState {
        EState_Reset = 3, //!< After Reset
        EState_Back = 4,  //!< The animation of the back button has finished
        EState_Wait = 5,  //!< Waiting for a button, or playing its animation
        EState_End = 6,   //!< The A button animation has finished
    };

    enum EButtonState {
        EButtonState_Idle,   //!< Before the explanation is set up
        EButtonState_Ready,  //!< Waiting for a button
        EButtonState_Back,   //!< Playing the animation of the back button
        EButtonState_Delay,  //!< One frame before the A button works
        EButtonState_Pushed, //!< Playing the A button animation
    };

public:
    // MATCH: The class has no destructor and no constructor of its own. The
    // vtable has no slot for a destructor.

    virtual void Create(); // at 0x8
    virtual void Load(EGG::Archive* pArchive,
                      EGG::Archive* pStaticArchive); // at 0xC
    virtual void Reset();                            // at 0x10
    virtual void Calc();                             // at 0x14
    virtual void Draw();                             // at 0x18
    virtual void VF_0x1C();                          // at 0x1C

    void SetPosition(nw4r::math::VEC2 pos);
    void SetEvent(int event);
    bool IsEnd() const;
    bool IsBack() const;
    void Hide();
    void UpdateButton();

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

    void DrawCursor() {
        mFrameCursor.Draw();
    }

private:
    //! Animations of the A button
    enum EAnm {
        EAnm_None = 0, //!< First frame of the pressed animation
        EAnm_Push = 3,
    };

    enum ECursorState {
        ECursorState_Back = 0, //!< Pointer is on the back button
        ECursorState_None = 2, //!< Pointer is not on the back button
    };

    //! ID of the A button
    static const int BUTTON_OK = 0;

private:
    void StartWait();
    void SetGameScreen(int event);
    void ResetPanes();

private:
    s32 mState;                           // at 0x4, see EState
    s32 mCursorState;                     // at 0x8, see ECursorState
    u8 _C[0x24 - 0xC];                    // at 0xC
    nw4r::lyt::Pane* mpGameScreenPane;    // at 0x24
    u8 _28[0x34 - 0x28];                  // at 0x28
    RPSysLytAnmObj* mpGameScreenAnm;      // at 0x34, one picture per frame
    RPSysLytTextBox* mpTitleText;         // at 0x38
    RPSysLytTextBox* mpCommentText;       // at 0x3C
    RPSysLytTextBox* mpOkText;            // at 0x40
    u8 _44[0x48 - 0x44];                  // at 0x44
    s32 mUnk48;                           // at 0x48, set to -1, never read
    s32 mButtonState;                     // at 0x4C, see EButtonState
    u8 _50[0x54 - 0x50];                  // at 0x50
    RPSportsLayoutButtonMgr* mpButtonMgr; // at 0x54
    RPUtlLytButton* mpOkButton;           // at 0x58
    s32 mTimer;                           // at 0x5C, frames left
    u8 _60[0x74 - 0x60];                  // at 0x60
    bool mIsPointerValid;                 // at 0x74, never read
    bool mUnk75;                          // at 0x75, never read
    u8 _76[0x7C - 0x76];                  // at 0x76
    nw4r::lyt::Pane* mpRootPane;          // at 0x7C
    EGG::Vector2f mCursorPos;             // at 0x80, for the back button
    u8 _88[0x8C - 0x88];                  // at 0x88
    RPSysLayout* mpLayout;                // at 0x8C
    RPSportsLytMenuFrame* mpMenuFrame;    // at 0x90
    u8 _94[0x98 - 0x94];                  // at 0x94
    RPUtlLytFrameCursor mFrameCursor;     // at 0x98, never loaded or shown
    RPSysLytResAccessor* mpResAccessor;   // at 0x2F0
    RPSysMessage* mpCommonMessage;        // at 0x2F4
    RPSysMessage* mpSportsMessage;        // at 0x2F8
};

//! @}

#endif
