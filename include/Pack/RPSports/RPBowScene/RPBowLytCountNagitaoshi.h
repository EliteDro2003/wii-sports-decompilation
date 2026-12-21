#ifndef RP_SPORTS_BOW_LYT_COUNT_NAGITAOSHI_H
#define RP_SPORTS_BOW_LYT_COUNT_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

struct PowerThrowsRoundPane {
    // total size: 0x1C
    RPSysLytAnmObj* anmObjs[4];  // offset 0x0, size 0x10
    s32 activeIdx;               // offset 0x10, size 0x4
    nw4r::lyt::Pane* pane1;      // offset 0x14, size 0x4
    nw4r::lyt::Pane* pane2;      // offset 0x18, size 0x4
};

class RPBowLytCountNagitaoshi : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    void CalcState(const SceneContext* pContext);
    void CalcText(const SceneContext* pContext);
    void CalcPanes(const SceneContext* pContext);

    RPSysLayout* mpLayout;               // offset 0xC, size 0x4
    s32 mAnimationState;                 // offset 0x10, size 0x4
    nw4r::lyt::Pane* mpRootPane;         // offset 0x14, size 0x4
    PowerThrowsRoundPane mAnmPanes[10];  // offset 0x18, size 0x118
    RPSysLytTextBox* mpTextBoxes[2][2];  // offset 0x130, size 0x10
    RPSysMessage* mpMessage;             // offset 0x140, size 0x4

};

//! @}

#endif
