#ifndef RP_SPORTS_BOW_LYT_COUNT_NAGITAOSHI_H
#define RP_SPORTS_BOW_LYT_COUNT_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

/**
 * @brief One ball of RPBowLytCountNagitaoshi
 */
struct PowerThrowsRoundPane {
    // total size: 0x1C

    //! Number of ball colors
    static const int COLOR_NUM = 4;

    RPSysLytAnmObj* colorAnms[COLOR_NUM]; // offset 0x0, size 0x10
    //! Color that is shown, or -1
    s32 activeColor;                      // offset 0x10, size 0x4
    //! The ball. Hidden after its throw
    nw4r::lyt::Pane* ballPane;            // offset 0x14, size 0x4
    //! The mark of a strike
    nw4r::lyt::Pane* checkPane;           // offset 0x18, size 0x4
};

/**
 * @brief Balls left and score of Power Throws (bwgCount_01.brlyt)
 * @details There are ten balls, and the last one is used first.
 */
class RPBowLytCountNagitaoshi : public RPSportsLayoutBase {
public:
    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    //! Number of throws in a game
    static const int BALL_NUM = 10;

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    void CalcState(const SceneContext* pContext);
    void CalcText(const SceneContext* pContext);

    RPSysLayout* mpLayout;                 // offset 0xC, size 0x4
    s32 mAnimationState;                   // offset 0x10, size 0x4 (EState)
    nw4r::lyt::Pane* mpRootPane;           // offset 0x14, size 0x4 (not used)
    PowerThrowsRoundPane mBalls[BALL_NUM]; // offset 0x18, size 0x118
    //! Boxes of the score: two for "pin", then two for "pins"
    RPSysLytTextBox* mpTextBoxes[2][2];    // offset 0x130, size 0x10
    RPSysMessage* mpMessage;               // offset 0x140, size 0x4
};

//! @}

#endif
