#ifndef RP_SPORTS_BOW_LYT_PIN_H
#define RP_SPORTS_BOW_LYT_PIN_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The ten pins, with the fallen ones hidden (pin_00.brlyt)
 * @details It is on the left side of the screen for a player who throws with
 * the right hand, and else on the right side. In the challenge trainings it is
 * always on the right side.
 */
class RPBowLytPin : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    static const int PIN_NUM = 10;

    virtual ~RPBowLytPin();

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;                 // offset 0x10, size 0x4
    s32 mAnimationState;                   // offset 0x14, size 0x4 (EState)
    nw4r::lyt::Pane* mpRootPane;           // offset 0x18, size 0x4
    nw4r::lyt::Pane* mpPinPanes[PIN_NUM];  // offset 0x1C, size 0x28
};

//! @}

#endif
