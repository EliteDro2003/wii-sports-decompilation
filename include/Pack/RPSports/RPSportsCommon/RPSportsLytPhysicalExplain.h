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

/**
 * @brief Explanation screen shown before each fitness test event
 * (training_01.brlyt)
 * @details The class name is from upstream's unit name. The member and
 * function names are guesses. RPSportsPhysicalExplainScene owns it. The
 * vtable has no destructor and the constructor is inline (it only stores the
 * vtable).
 */
class RPSportsLytPhysicalExplain {
public:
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
     * @brief Sets the title and comment for a fitness test event
     *
     * @param event Event index
     */
    void SetEvent(int event);

    /**
     * @brief Sets the level text
     *
     * @param level Level index
     */
    void SetLevel(int level);

    /**
     * @brief Tests whether the explanation has finished
     */
    bool IsEnd() const;

    /**
     * @brief Waits for the A button and plays its animation
     */
    void UpdateButton();

private:
    /**
     * @brief Starts waiting for the A button
     */
    void StartWait();

    /**
     * @brief Sets the game screen picture for a fitness test event
     *
     * @param event Event index
     */
    void SetGameScreen(int event);

    /**
     * @brief Sets up the OK button and the game screen pane
     */
    void ResetPanes();

private:
    s32 mState;                         // at 0x4
    s32 mUnk8;                          // at 0x8
    nw4r::lyt::Pane* mpGameScreenPane;  // at 0xC
    RPSysLytAnmObj* mpGameScreenAnm;    // at 0x10
    RPSysLytTextBox* mpTitleText;       // at 0x14
    RPSysLytTextBox* mpCommentText;     // at 0x18
    RPSysLytTextBox* mpOkText;          // at 0x1C
    RPSysLytTextBox* mpLevelText;       // at 0x20
    s32 mUnk24;                         // at 0x24
    s32 mButtonState;                   // at 0x28
    u8 _2C[0x30 - 0x2C];                // at 0x2C
    RPSportsLayoutButtonMgr* mpButtonMgr; // at 0x30
    RPUtlLytButton* mpOkButton;         // at 0x34
    s32 mTimer;                         // at 0x38
    u8 _3C[0x4C - 0x3C];                // at 0x3C
    bool mIsPointerValid;               // at 0x4C
    bool mUnk4D;                        // at 0x4D
    u8 _4E[0x54 - 0x4E];                // at 0x4E
    nw4r::lyt::Pane* mpRootPane;        // at 0x54
    nw4r::math::VEC2 mCursorPos;        // at 0x58
    u8 _60[0x64 - 0x60];                // at 0x60
    RPSysLayout* mpLayout;              // at 0x64
    RPSysLytAnmObj* mpInAlphaAnm;       // at 0x68
    RPSysLytResAccessor* mpResAccessor; // at 0x6C
    RPSysMessage* mpCommonMessage;      // at 0x70
    RPSysMessage* mpSportsMessage;      // at 0x74
};

//! @}

#endif
