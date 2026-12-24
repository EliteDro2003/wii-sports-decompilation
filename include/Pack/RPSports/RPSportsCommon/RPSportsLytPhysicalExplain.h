#ifndef RP_SPORTS_COMMON_PHYSICAL_EXPLAIN_LYT_H
#define RP_SPORTS_COMMON_PHYSICAL_EXPLAIN_LYT_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLayoutButtonMgr;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;
class RPUtlLytButton;

// NOTE: Only the class name is official (from upstream's unit name). The other
// names are guesses.

/**
 * @brief Explanation screen shown before each Wii Fitness event
 * (training_01.brlyt)
 * @details RPSportsPhysicalPreviewScene owns it. The screen shows the number of
 * the event ("First event"...), its title, a comment and a picture of the game.
 * SetEvent fills it in, then it waits for the A button. The scene goes on once
 * IsEnd returns true.
 *
 * RPSportsLytTrainingExplain does the same for the training games, with a back
 * button.
 */
class RPSportsLytPhysicalExplain {
public:
    //! Number of events: 3 for each of the 5 sports
    static const int EVENT_MAX = 15;

    enum EState {
        EState_Reset = 3, //!< After Reset
        EState_Wait = 5,  //!< Waiting for the A button
        EState_End = 6,   //!< The A button animation has finished
    };

    enum EButtonState {
        EButtonState_Idle,       //!< Before the explanation is set up
        EButtonState_Ready,      //!< Waiting for the A button
        EButtonState_Delay = 3,  //!< Short delay before the A button works
        EButtonState_Pushed = 4, //!< Playing the A button animation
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

    void SetEvent(int event);
    void SetEventNo(int idx);
    bool IsEnd() const;
    void UpdateButton();

private:
    //! Animations of the button
    enum EAnm {
        EAnm_None = 0, //!< First frame of the pressed animation
        EAnm_Push = 3,
    };

    //! ID of the only button
    static const int BUTTON_OK = 0;

private:
    void StartWait();
    void SetGameScreen(int event);
    void ResetPanes();

private:
    s32 mState;                           // at 0x4
    s32 mUnk8;                            // at 0x8, set to 2, never read
    nw4r::lyt::Pane* mpGameScreenPane;    // at 0xC
    RPSysLytAnmObj* mpGameScreenAnm;      // at 0x10, one picture per frame
    RPSysLytTextBox* mpTitleText;         // at 0x14
    RPSysLytTextBox* mpCommentText;       // at 0x18
    RPSysLytTextBox* mpOkText;            // at 0x1C
    RPSysLytTextBox* mpEventNoText;       // at 0x20
    s32 mUnk24;                           // at 0x24, set to -1, never read
    s32 mButtonState;                     // at 0x28
    u8 _2C[0x30 - 0x2C];                  // at 0x2C
    RPSportsLayoutButtonMgr* mpButtonMgr; // at 0x30
    RPUtlLytButton* mpOkButton;           // at 0x34
    s32 mTimer;                           // at 0x38, frames left
    u8 _3C[0x4C - 0x3C];                  // at 0x3C
    bool mIsPointerValid;                 // at 0x4C, never read
    bool mUnk4D;                          // at 0x4D, never read
    u8 _4E[0x54 - 0x4E];                  // at 0x4E
    nw4r::lyt::Pane* mpRootPane;          // at 0x54
    nw4r::math::VEC2 mCursorPos;          // at 0x58, never read
    u8 _60[0x64 - 0x60];                  // at 0x60
    RPSysLayout* mpLayout;                // at 0x64
    RPSysLytAnmObj* mpInAlphaAnm;         // at 0x68, loaded but never played
    RPSysLytResAccessor* mpResAccessor;   // at 0x6C
    RPSysMessage* mpCommonMessage;        // at 0x70, loaded but never used
    RPSysMessage* mpSportsMessage;        // at 0x74
};

//! @}

#endif
