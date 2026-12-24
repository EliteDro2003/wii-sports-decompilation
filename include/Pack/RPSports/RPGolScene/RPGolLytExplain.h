#ifndef RP_SPORTS_GOL_LYT_EXPLAIN_H
#define RP_SPORTS_GOL_LYT_EXPLAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pictures that explain how to swing (glfExplanation_00.brlyt)
 * @details RPGolLayoutManager owns it. RPGolSequenceStroke can show it before
 * the first shot of a game (RPGolPlayerManager::SetupExplain decides): first
 * with the practice swing, then with the shot. There is one picture for each
 * hand, and only the one for the current player is visible.
 */
class RPGolLytExplain : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed, //!< Hidden
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Open
        EState_Out,    //!< Playing the out animation
    };

    enum EAnm {
        EAnm_In,
        EAnm_Out,
        EAnm_ExpSwing, //!< Practice swing (RPGolLayoutArg::mExplainAnm is 0)
        EAnm_ExpShot,  //!< Shot (RPGolLayoutArg::mExplainAnm is 1)
        EAnm_Max
    };

    //! Picture for one hand
    struct Item {
        nw4r::lyt::Pane* pRoot;          // at 0x0
        nw4r::lyt::Pane* pPicture;       // at 0x4
        RPSysLytAnmObj* pAnms[EAnm_Max]; // at 0x8
        int anm; // at 0x18, mExplainAnm that is playing now, or -1
    };

    static const int ITEM_MAX = 2;

    RPSysLayout* mpLayout;       // at 0xC
    int mState;                  // at 0x10, EState
    RPSysLytAnmObj* mpInAnm;     // at 0x14, not used
    RPSysLytAnmObj* mpOutAnm;    // at 0x18, not used
    nw4r::lyt::Pane* mpRootPane; // at 0x1C, not used
    Item mItems[ITEM_MAX];       // at 0x20, 0 left-handed, 1 right-handed
};

//! @}

#endif
