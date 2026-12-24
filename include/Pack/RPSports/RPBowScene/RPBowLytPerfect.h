#ifndef RP_SPORTS_BOW_LYT_PERFECT_H
#define RP_SPORTS_BOW_LYT_PERFECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief "Perfect!" banner, with two effects (bwgText_05.brlyt)
 */
class RPBowLytPerfect : public RPSportsLayoutBase {
public:
    // total size: 0x24

    enum EState {
        EState_Closed,
        EState_Wait, //!< Open
        EState_In,   //!< Playing the in animation
        EState_Out,  //!< Playing the out animation
    };

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    RPSysEffect* mpHubukiEffect;  // offset 0x10, size 0x4 (goes on while open)
    s32 mState;                   // offset 0x14, size 0x4 (EState)
    RPSysLytAnmObj* mpAnmIn;      // offset 0x18, size 0x4
    RPSysLytAnmObj* mpAnmOut;     // offset 0x1C, size 0x4
    //! The effects are at the position of this pane
    nw4r::lyt::Pane* mpRootPane;  // offset 0x20, size 0x4
};

//! @}

#endif
