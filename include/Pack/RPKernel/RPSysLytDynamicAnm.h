#ifndef RP_KERNEL_LYT_DYNAMIC_ANM_H
#define RP_KERNEL_LYT_DYNAMIC_ANM_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/lyt.h>
#include <nw4r/ut.h>

//! @addtogroup rp_kernel
//! @{

/**
 * @brief Slides a pane of a layout in or out over a screen edge, and fades it
 *
 * RPSysLayout creates one for each pane whose user data asks for it: a letter
 * for the direction (u, d, l or r) and the number of frames. It also resets
 * and calculates them, and its startDynAnmIn and startDynAnmOut start them.
 *
 * The pane starts outside of the screen and invisible. Its inner position and
 * its alpha are those from the layout file.
 */
class RPSysLytDynamicAnm {
public:
    /**
     * @brief Direction in which the pane will animate out
     */
    enum EDirection {
        cDirection_Up,    //!< Leave through the top screen edge
        cDirection_Down,  //!< Leave through the bottom screen edge
        cDirection_Left,  //!< Leave through the left screen edge
        cDirection_Right, //!< Leave through the right screen edge
        cDirection_None,  //!< Do not move
    };

public:
    RPSysLytDynamicAnm(nw4r::lyt::Pane* pPane, EDirection direction,
                       s16 frameNum);

    void reset();
    void reverseDynAnmHDirection(bool reverse);

    void startAnmIn(s16 frame = -1);
    void startAnmOut(s16 frame = -1);

    void calc();

    /**
     * @brief Tests whether the pane is inside and at rest
     *
     * This becomes true one calc after the pane has arrived.
     */
    bool isFinishedAnmIn() const {
        return mState == cState_FinishIn;
    }

    /**
     * @brief Tests whether the pane is outside and at rest
     *
     * This becomes true one calc after the pane has arrived.
     */
    bool isFinishedAnmOut() const {
        return mState == cState_FinishOut;
    }

private:
    /**
     * @brief Animation state
     */
    enum EState {
        cState_FinishOut, //!< The pane is outside
        cState_StartIn,   //!< The pane moves in
        cState_FinishIn,  //!< The pane is inside
        cState_StartOut,  //!< The pane moves out
        cState_None,      //!< No request (only for mNextState)
    };

private:
    //! Current animation state
    s16 mState; // at 0x0
    //! State that the next calc changes to
    s16 mNextState; // at 0x2

    //! Current frame of the animation
    s16 mFrame; // at 0x4
    //! Number of frames in the animation
    s16 mFrameNum; // at 0x6
    //! Frame that the requested movement starts from
    s16 mNextFrame; // at 0x8
    //! Direction from the layout file, which a reversal does not change
    EDirection mDirection; // at 0xC

    //! Pane to animate
    nw4r::lyt::Pane* mpPane; // at 0x10
    //! Alpha of the pane when it is inside
    u8 mBaseAlpha; // at 0x14

    //! Position of the pane when it is inside
    EGG::Vector3f mInPosition; // at 0x18
    //! Position of the pane when it is outside
    EGG::Vector3f mOutPosition; // at 0x24

public:
    //! Linked-list node
    NW4R_UT_LIST_LINK_DECL(); // at 0x30

private:
    // The names are guesses, after the text in the data
    static const u32* spFeelMie;
    static const u32 cFeelMie[];
};

//! @}

#endif
