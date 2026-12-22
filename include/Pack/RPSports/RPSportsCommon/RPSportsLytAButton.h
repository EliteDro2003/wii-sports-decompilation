#ifndef RP_SPORTS_COMMON_BUTTON_A_H
#define RP_SPORTS_COMMON_BUTTON_A_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Animated "A button" prompt (ABotton.arc) shown over another layout
 * @details Bowling's tutorial and RPSysTutorialWinMgr attach it to a pane of
 * their own layout.
 */
class RPSportsLytAButton {
public:
    enum EState {
        EState_Closed, //!< Hidden
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Shown, blinking
        EState_Out,    //!< Playing the out animation
    };

public:
    /**
     * @brief Loads the layout from AButton.arc
     *
     * @param pArchive Archive holding AButton.arc
     * @param pHeap Heap for the layout
     */
    void Init(EGG::Archive* pArchive, EGG::Heap* pHeap);

    /**
     * @brief Detaches and hides the prompt
     */
    void Reset();

    /**
     * @brief Updates the animations
     */
    void Calc();

    /**
     * @brief Draws the prompt if it is shown
     */
    void Draw();

    /**
     * @brief Attaches the prompt to a pane and starts the in animation
     *
     * @param pParent New parent pane (NULL keeps the current one)
     * @param x Position relative to the parent
     * @param y Position relative to the parent
     */
    void Open(nw4r::lyt::Pane* pParent, f32 x, f32 y);

    /**
     * @brief Starts the out animation
     */
    void Close();

    /**
     * @brief Tests whether the prompt is fully shown
     */
    bool IsWait() const;

    /**
     * @brief Tests whether the prompt is hidden
     */
    bool IsClosed() const;

    /**
     * @brief Sets whether the root pane is visible
     */
    void SetRootVisible(bool visible) {
        mRootVisible = visible;
    }

private:
    RPSysLayout* mpLayout;            // at 0x0
    RPSysLytAnmObj* mpInAnm;          // at 0x4
    RPSysLytAnmObj* mpOutAnm;         // at 0x8
    RPSysLytAnmObj* mpBlinkAnm;       // at 0xC
    nw4r::lyt::Pane* mpRootPane;      // at 0x10
    nw4r::lyt::Pane* mpParentPane;    // at 0x14
    nw4r::lyt::Pane* mpButtonPane;    // at 0x18
    s32 mState;                       // at 0x1C
    bool mIsDraw;                     // at 0x20
    bool mRootVisible;                // at 0x21
};

//! @}

#endif
