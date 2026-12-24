#ifndef RP_SPORTS_BOW_LYT_COUNT_H
#define RP_SPORTS_BOW_LYT_COUNT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

/**
 * @brief One ball of RPBowLytCount
 */
struct TrainingLifePane {
    // total size: 0x28

    enum ESize {
        ESize_Big,   //!< The current ball
        ESize_Small, //!< All other balls
        ESize_Max
    };

    //! The first one is for a used ball. The others are the ball colors
    static const int COLOR_NUM = 5;

    RPSysLytAnmObj* sizeAnms[ESize_Max];  // offset 0x0, size 0x8
    //! Size that is shown, or -1
    s32 activeSize;                       // offset 0x8, size 0x4
    RPSysLytAnmObj* colorAnms[COLOR_NUM]; // offset 0xC, size 0x14
    //! Color that is shown, or -1
    s32 activeColor;                      // offset 0x20, size 0x4
    nw4r::lyt::Pane* pane;                // offset 0x24, size 0x4
};

/**
 * @brief Balls left in the challenge trainings (bwgCount_00.brlyt)
 * @details The player starts with five balls and loses one with each miss. The
 * next ball to lose is larger than the others.
 */
class RPBowLytCount : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    //! Number of misses until the game is over
    static const int BALL_NUM = 5;

    virtual ~RPBowLytCount();

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    void CalcState(const SceneContext* pContext);

    RPSysLayout* mpLayout;             // offset 0x10, size 0x4
    s32 mAnimationState;               // offset 0x14, size 0x4 (EState)
    nw4r::lyt::Pane* mpRootPane;       // offset 0x18, size 0x4 (not used)
    TrainingLifePane mBalls[BALL_NUM]; // offset 0x1C, size 0xC8
};

//! @}

#endif
