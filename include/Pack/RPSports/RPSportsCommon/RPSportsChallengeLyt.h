#ifndef RP_SPORTS_COMMON_CHALLENGE_LYT_H
#define RP_SPORTS_COMMON_CHALLENGE_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief "Challenge" pop-up (challenge_00.brlyt)
 * @details The name is from the layout file, not from the game's symbols.
 */
class RPSportsChallengeLyt : public RPSportsLayoutBase {
public:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                       // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                        // at 0x18
    virtual bool IsClosed();                    // at 0x28

private:
    RPSysLayout* mpLayout;        // at 0xC
    RPSysLytAnmObj* mpInAnm;      // at 0x10
    RPSysLytAnmObj* mpOutAnm;     // at 0x14
    RPSysLytTextBox* mpTextBox0;  // at 0x18
    RPSysLytTextBox* mpTextBox1;  // at 0x1C
    s32 mState;                   // at 0x20
};

//! @}

#endif
