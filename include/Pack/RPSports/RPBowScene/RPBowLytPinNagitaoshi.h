#ifndef RP_SPORTS_BOW_LYT_PIN_NAGITAOSHI_H
#define RP_SPORTS_BOW_LYT_PIN_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The parts of RPBowLytPinNagitaoshi that come with one stage
 */
struct StagePane {
    // total size: 0xC

    // The row of pins that the stage adds. NULL for the first stage
    nw4r::lyt::Pane* lineBG;  // offset 0x0, size 0x4
    nw4r::lyt::Pane* line;    // offset 0x4, size 0x4
    //! Played when the layout opens in this stage
    RPSysLytAnmObj* stageAnm; // offset 0x8, size 0x4
};

/**
 * @brief The pins of Power Throws, with the fallen ones hidden (pin_01.brlyt)
 * @details Each stage has one more row of pins than the last: from 4 rows with
 * 10 pins to 13 rows with 91 pins.
 */
class RPBowLytPinNagitaoshi : public RPSportsLayoutBase,
                              public IRPSysHostIOSocket {
public:
    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    static const int STAGE_NUM = 10;
    //! Number of pins in the last stage
    static const int PIN_NUM = 91;

    virtual ~RPBowLytPinNagitaoshi();

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;             // offset 0x10, size 0x4
    s32 mAnimationState;               // offset 0x14, size 0x4 (EState)
    nw4r::lyt::Pane* mpRootPane;       // offset 0x18, size 0x4 (not used)
    StagePane mStages[STAGE_NUM];      // offset 0x1C, size 0x78
    nw4r::lyt::Pane* mpPins[PIN_NUM];  // offset 0x94, size 0x16C
};

//! @}

#endif
