#ifndef RP_SPORTS_BOW_LYT_COUNT_H
#define RP_SPORTS_BOW_LYT_COUNT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

struct TrainingLifePane {
    // total size: 0x28
    RPSysLytAnmObj* ballObjs[2];   // offset 0x0, size 0x8 (big ball, small ball)
    s32 activeIdx1;                // offset 0x8, size 0x4
    RPSysLytAnmObj* colors[5];     // offset 0xC, size 0x14
    s32 activeIdx2;                // offset 0x20, size 0x4
    nw4r::lyt::Pane* pane;         // offset 0x24, size 0x4
};

class RPBowLytCount : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    virtual ~RPBowLytCount();

    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    void CalcState(const SceneContext* pContext);

    RPSysLayout* mpLayout;          // offset 0x10, size 0x4
    s32 mAnimationState;            // offset 0x14, size 0x4
    nw4r::lyt::Pane* mpRootPane;    // offset 0x18, size 0x4
    TrainingLifePane mAnmPanes[5];  // offset 0x1C, size 0xC8

};

//! @}

#endif
