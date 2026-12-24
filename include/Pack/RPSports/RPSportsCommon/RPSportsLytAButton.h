#ifndef RP_SPORTS_COMMON_LYT_A_BUTTON_H
#define RP_SPORTS_COMMON_LYT_A_BUTTON_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Blinking "A button" prompt (AButton.arc) inside another layout
 * @details It shows the button only. The owner reads the remotes. Owners are
 * RPSportsSkipAButton, the message windows (RPSysMessageWinMgr), the fitness
 * test result and the Bowling tutorial. Open hangs the root pane of the prompt
 * into a pane of the owner's layout, so the prompt moves with that layout.
 */
class RPSportsLytAButton {
public:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_Closed, //!< Hidden
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Shown, blinking
        EState_Out,    //!< Playing the out animation, not drawn by Draw
    };

public:
    void Init(EGG::Archive* pArchive, EGG::Heap* pHeap);

    void Reset();
    void Calc();
    void Draw();
    void Open(nw4r::lyt::Pane* pParent, f32 x, f32 y);
    void Close();

    bool IsWait() const;
    bool IsClosed() const;

    /**
     * @brief Sets whether the root pane is visible, from the next Calc on
     * @details Open makes it visible again.
     */
    void SetRootVisible(bool visible) {
        mRootVisible = visible;
    }

private:
    RPSysLayout* mpLayout;         // at 0x0
    RPSysLytAnmObj* mpInAnm;       // at 0x4
    RPSysLytAnmObj* mpOutAnm;      // at 0x8
    RPSysLytAnmObj* mpBlinkAnm;    // at 0xC
    nw4r::lyt::Pane* mpRootPane;   // at 0x10
    nw4r::lyt::Pane* mpParentPane; // at 0x14, pane of the owner's layout
    nw4r::lyt::Pane* mpButtonPane; // at 0x18, target of mpInAnm and mpBlinkAnm
    s32 mState;                    // at 0x1C, see EState
    bool mIsDraw;                  // at 0x20
    bool mRootVisible;             // at 0x21
};

//! @}

#endif
