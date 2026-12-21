#ifndef RP_SPORTS_BOW_LYT_PIN_NAGITAOSHI_H
#define RP_SPORTS_BOW_LYT_PIN_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

struct StagePane {
    // total size: 0xC
    nw4r::lyt::Pane* lineBG;   // offset 0x0, size 0x4
    nw4r::lyt::Pane* line;     // offset 0x4, size 0x4
    RPSysLytAnmObj* stageAnm;  // offset 0x8, size 0x4
};

class RPBowLytPinNagitaoshi : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    virtual ~RPBowLytPinNagitaoshi();

    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    RPSysLayout* mpLayout;        // offset 0x10, size 0x4
    s32 mAnimationState;          // offset 0x14, size 0x4
    nw4r::lyt::Pane* mpRootPane;  // offset 0x18, size 0x4
    StagePane mStages[10];        // offset 0x1C, size 0x78
    nw4r::lyt::Pane* mpPins[91];  // offset 0x94, size 0x16C

};

//! @}

#endif
