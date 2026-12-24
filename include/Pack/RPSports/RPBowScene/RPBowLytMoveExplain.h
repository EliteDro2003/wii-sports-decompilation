#ifndef RP_SPORTS_BOW_LYT_MOVE_EXPLAIN_H
#define RP_SPORTS_BOW_LYT_MOVE_EXPLAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Help for the aim: the A button and the D-pad (bwgMoveExp_00.brlyt)
 * @details The D-pad moves or turns the player, and the A button switches
 * between the two. The text at the D-pad shows the current one. One more hint,
 * "Back", is lit while the player looks at the pins up close.
 */
class RPBowLytMoveExplain : public RPSportsLayoutBase,
                            public IRPSysHostIOSocket {
public:
    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    //! What the D-pad does
    enum EMode {
        EMode_Move,
        EMode_Turn,
    };

    //! Animation of the "Back" hint
    enum EBackAnm {
        EBackAnm_On,
        EBackAnm_Off,
        EBackAnm_Max
    };

    virtual ~RPBowLytMoveExplain();

    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout;              // offset 0x10, size 0x4
    s32 mState;                         // offset 0x14, size 0x4 (EState)
    nw4r::lyt::Pane* mpRootPane;        // offset 0x18, size 0x4
    RPSysLytAnmObj* mpBlinkAnm;         // offset 0x1C, size 0x4
    nw4r::lyt::Pane* mpPlusButton00;    // offset 0x20, size 0x4 (blinks)

    // Two boxes with the mode, and two with "Switch"
    RPSysLytTextBox* mpPlusText00;      // offset 0x24, size 0x4
    RPSysLytTextBox* mpPlusText01;      // offset 0x28, size 0x4
    RPSysLytTextBox* mpAText00;         // offset 0x2C, size 0x4
    RPSysLytTextBox* mpAText01;         // offset 0x30, size 0x4
    RPSysMessage* mpMessage;            // offset 0x34, size 0x4

    // The change animation starts as soon as the mode changes. The text follows
    // a few frames later.

    //! Current mode (EMode)
    u32 mMode;                          // offset 0x38, size 0x4
    //! Mode in the text. Calc sets it to -1 to write the text again at once
    s32 mTextMode;                      // offset 0x3C, size 0x4
    //! Mode for which the change animation was started
    u32 mAnmMode;                       // offset 0x40, size 0x4
    //! Frames in which the text was not up to date
    s32 mTextTimer;                     // offset 0x44, size 0x4
    RPSysLytAnmObj* mpChangeAnm[2];     // offset 0x48, size 0x8
    nw4r::lyt::Pane* mpChangePanes[2];  // offset 0x50, size 0x8

    //! Animations of the "Back" hint: by EBackAnm, then by pane
    RPSysLytAnmObj* mpBackAnm[EBackAnm_Max][2]; // offset 0x58, size 0x10
    nw4r::lyt::Pane* mpBackPanes[2];    // offset 0x68, size 0x8
    s32 mBackAnmIdx;                    // offset 0x70, size 0x4 (EBackAnm)
};

//! @}

#endif
