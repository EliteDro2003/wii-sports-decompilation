#ifndef RP_SPORTS_BOW_LYT_TEXT_H
#define RP_SPORTS_BOW_LYT_TEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

class RPSportsLytAButton;
struct SceneContext;

//! @addtogroup rp_bow
//! @{

// The text layouts of Bowling. RPBowLayoutManager owns them and tells them when
// to open. A shadow is a second text box with the same message.

/**
 * @brief Tells the player to raise the Wii Remote and hold the B Button
 * (bwgText_00.brlyt)
 * @details While SceneContext::isSwingReady is set, a picture shows too.
 */
class RPBowGuidanceLayout : public RPSportsLayoutBase {
public:
    // total size: 0x2C

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    s32 mAnimationState;          // offset 0x10, size 0x4 (EState)
    RPSysLytAnmObj* mpInAnm;      // offset 0x14, size 0x4
    RPSysLytAnmObj* mpOutAnm;     // offset 0x18, size 0x4
    RPSysMessage* mpMessage;      // offset 0x1C, size 0x4
    RPSysLytTextBox* mpTextBox;   // offset 0x20, size 0x4
    nw4r::lyt::Pane* mpReadyPane; // offset 0x24, size 0x4
    //! SceneContext::isSwingReady of the last frame
    bool mWasSwingReady;          // offset 0x28, size 0x1
    u8 pad_29[0x3];               // offset 0x29, size 0x3
};

/**
 * @brief Shows how many pins the ball hit, or that it missed
 * (bwgText_01.brlyt)
 * @details After a strike in Power Throws there is also an "x2", because the
 * pins count twice.
 */
class RPBowEventTextLayout : public RPSportsLayoutBase {
public:
    // total size: 0x4C

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Not used, the text closes at once
    };

    enum EText {
        EText_Big, //!< Always hidden
        EText_Small,
        EText_Max
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;                      // offset 0xC, size 0x4
    //! Text and shadow, by EText
    RPSysLytTextBox* mpTextBoxes[EText_Max][2]; // offset 0x10, size 0x10
    RPSysMessage* mpMessage;                    // offset 0x20, size 0x4
    // The same animation, once for each pane (see also mpDoubleInAnm)
    RPSysLytAnmObj* mpBigInAnm;                 // offset 0x24, size 0x4
    RPSysLytAnmObj* mpSmallInAnm;               // offset 0x28, size 0x4
    s32 mAnimationState;                        // offset 0x2C, size 0x4
    nw4r::lyt::Pane* mpBigPane;                 // offset 0x30, size 0x4
    nw4r::lyt::Pane* mpSmallPane;               // offset 0x34, size 0x4
    //! "x2" and its shadow (not used after Init)
    RPSysLytTextBox* mpDoubleText;              // offset 0x38, size 0x4
    RPSysLytTextBox* mpDoubleShadow;            // offset 0x3C, size 0x4
    RPSysLytAnmObj* mpDoubleInAnm;              // offset 0x40, size 0x4
    nw4r::lyt::Pane* mpDoublePane;              // offset 0x44, size 0x4
    //! Frames since the text opened (not read)
    s32 mFrameCount;                            // offset 0x48, size 0x4
};

/**
 * @brief Shows the number of the stage in the challenge trainings
 * (bwgText_02.brlyt)
 */
class RPBowTrainingStageLayout : public RPSportsLayoutBase {
public:
    // total size: 0x20

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;          // offset 0xC, size 0x4
    s32 mAnimationState;            // offset 0x10, size 0x4 (EState)
    RPSysLytTextBox* mpStageText;   // offset 0x14, size 0x4
    RPSysLytTextBox* mpStageShadow; // offset 0x18, size 0x4
    RPSysMessage* mpMessage;        // offset 0x1C, size 0x4
};

/**
 * @brief Shows the number of the stage and of its pins in Power Throws
 * (bwgText_03.brlyt)
 */
class RPBowPowerThrowsStageLayout : public RPSportsLayoutBase {
public:
    // total size: 0x28

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;          // offset 0xC, size 0x4
    s32 mAnimationState;            // offset 0x10, size 0x4 (EState)
    RPSysLytTextBox* mpStageText;   // offset 0x14, size 0x4
    RPSysLytTextBox* mpStageShadow; // offset 0x18, size 0x4
    RPSysLytTextBox* mpPinText;     // offset 0x1C, size 0x4
    RPSysLytTextBox* mpPinShadow;   // offset 0x20, size 0x4
    RPSysMessage* mpMessage;        // offset 0x24, size 0x4
};

/**
 * @brief Says that the game is finished (bwgText_04.brlyt)
 * @details It closes by itself, and opens again if it is still asked for.
 */
class RPBowGameOverLayout : public RPSportsLayoutBase {
public:
    // total size: 0x18

    enum EState {
        EState_Closed,
        EState_Open, //!< Playing the animation, which goes in and out again
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;      // offset 0xC, size 0x4
    s32 mAnimationState;        // offset 0x10, size 0x4 (EState)
    RPSysLytAnmObj* mpInOutAnm; // offset 0x14, size 0x4
};

/**
 * @brief Names two or more strikes in a row: "Double", "Turkey" and so on
 * (bwgStrike_00.brlyt)
 * @details It closes by itself, and opens again if it is still asked for. With
 * fewer strikes it does nothing.
 */
class RPBowStrikeLayout : public RPSportsLayoutBase {
public:
    // total size: 0x24

    enum EState {
        EState_Closed,
        EState_Open, //!< Playing the animation, which goes in and out again
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;           // offset 0xC, size 0x4
    s32 mAnimationState;             // offset 0x10, size 0x4 (EState)
    RPSysLytAnmObj* mpInOutAnm;      // offset 0x14, size 0x4
    RPSysLytTextBox* mpStrikeText;   // offset 0x18, size 0x4
    RPSysLytTextBox* mpStrikeShadow; // offset 0x1C, size 0x4
    RPSysMessage* mpMessage;         // offset 0x20, size 0x4
};

/**
 * @brief Explains how to throw the ball, with an animation and a blinking A
 * Button (bwgTutorial_00.brlyt)
 * @details The text is "Swing your arm while holding down B, and release it to
 * roll the ball."
 */
class RPBowTutorialLayout : public RPSportsLayoutBase {
public:
    // total size: 0x30

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;          // offset 0xC, size 0x4
    s32 mAnimationState;            // offset 0x10, size 0x4 (EState)
    RPSysLytAnmObj* mpInAnm;        // offset 0x14, size 0x4
    RPSysLytAnmObj* mpOutAnm;       // offset 0x18, size 0x4
    //! Shows how to swing. It only moves while the layout is open.
    RPSysLytAnmObj* mpLoopAnm;      // offset 0x1C, size 0x4
    RPSysMessage* mpMessage;        // offset 0x20, size 0x4
    //! Place of the A Button
    nw4r::lyt::Pane* mpAButtonPane; // offset 0x24, size 0x4
    RPSportsLytAButton* mpAButton;  // offset 0x28, size 0x4
    //! Part that mpLoopAnm moves
    nw4r::lyt::Pane* mpSwingPane;   // offset 0x2C, size 0x4
};

//! @}

#endif
