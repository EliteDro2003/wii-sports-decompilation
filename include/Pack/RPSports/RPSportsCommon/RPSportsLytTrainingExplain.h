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

/**
 * @brief Explanation screen shown before each training event
 * (training_01.brlyt)
 * @details The class name is from upstream's unit name. The member and
 * function names are guesses. RPSportsTrainingMenuScene owns it. It has the
 * same shape as RPSportsLytPhysicalExplain, plus a back button handled by the
 * menu frame. The vtable has no destructor and the constructor is inline (it
 * only constructs the frame cursor).
 */
class RPSportsLytTrainingExplain {
public:
    enum EState {
        EState_Reset = 3, //!< After Reset
        EState_Back = 4,  //!< The menu frame has closed after going back
        EState_Wait = 5,  //!< Waiting for the A button
        EState_End = 6,   //!< The A button animation has finished
    };

    enum EButtonState {
        EButtonState_Idle,       //!< Before the explanation is set up
        EButtonState_Ready,      //!< Waiting for the A button
        EButtonState_Back,       //!< Waiting for the menu frame to close
        EButtonState_Delay,      //!< One frame before the A button works
        EButtonState_Pushed,     //!< Playing the A button animation
    };

public:
    /**
     * @brief Creates the resource accessor
     */
    virtual void Create(); // at 0x8

    /**
     * @brief Loads the layout, animations and messages from training.arc
     *
     * @param pArchive Archive that holds training.arc
     * @param pStaticArchive Static archive (unused)
     */
    virtual void Load(EGG::Archive* pArchive,
                      EGG::Archive* pStaticArchive); // at 0xC

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14
    virtual void Draw();  // at 0x18
    virtual void VF_0x1C(); // at 0x1C

    /**
     * @brief Moves the whole layout
     *
     * @param pos New position of the root pane
     */
    void SetPosition(nw4r::math::VEC2 pos);

    /**
     * @brief Sets the title and comment for a training event
     *
     * @param event Event index
     */
    void SetEvent(int event);

    /**
     * @brief Tests whether the explanation has finished
     */
    bool IsEnd() const;

    /**
     * @brief Tests whether the player went back to the training menu
     */
    bool IsBack() const;

    /**
     * @brief Hides the layout
     */
    void Hide();

    /**
     * @brief Handles the back button and the A button
     */
    void UpdateButton();

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

    void DrawCursor() {
        mFrameCursor.Draw();
    }

private:
    /**
     * @brief Starts waiting for the A button
     */
    void StartWait();

    /**
     * @brief Sets the game screen picture for a training event
     *
     * @param event Event index
     */
    void SetGameScreen(int event);

    /**
     * @brief Sets up the OK button and the panes
     */
    void ResetPanes();

private:
    s32 mState;                           // at 0x4
    s32 mCursorState;                     // at 0x8 (2: off the back button)
    u8 _C[0x24 - 0xC];                    // at 0xC
    nw4r::lyt::Pane* mpGameScreenPane;    // at 0x24
    u8 _28[0x34 - 0x28];                  // at 0x28
    RPSysLytAnmObj* mpGameScreenAnm;      // at 0x34
    RPSysLytTextBox* mpTitleText;         // at 0x38
    RPSysLytTextBox* mpCommentText;       // at 0x3C
    RPSysLytTextBox* mpOkText;            // at 0x40
    u8 _44[0x48 - 0x44];                  // at 0x44
    s32 mUnk48;                           // at 0x48
    s32 mButtonState;                     // at 0x4C
    u8 _50[0x54 - 0x50];                  // at 0x50
    RPSportsLayoutButtonMgr* mpButtonMgr; // at 0x54
    RPUtlLytButton* mpOkButton;           // at 0x58
    s32 mTimer;                           // at 0x5C
    u8 _60[0x74 - 0x60];                  // at 0x60
    bool mIsPointerValid;                 // at 0x74
    bool mUnk75;                          // at 0x75
    u8 _76[0x7C - 0x76];                  // at 0x76
    nw4r::lyt::Pane* mpRootPane;          // at 0x7C
    EGG::Vector2f mCursorPos;             // at 0x80
    u8 _88[0x8C - 0x88];                  // at 0x88
    RPSysLayout* mpLayout;                // at 0x8C
    RPSportsLytMenuFrame* mpMenuFrame;    // at 0x90
    u8 _94[0x98 - 0x94];                  // at 0x94
    RPUtlLytFrameCursor mFrameCursor;     // at 0x98
    RPSysLytResAccessor* mpResAccessor;   // at 0x2F0
    RPSysMessage* mpCommonMessage;        // at 0x2F4
    RPSysMessage* mpSportsMessage;        // at 0x2F8
};

//! @}

#endif
