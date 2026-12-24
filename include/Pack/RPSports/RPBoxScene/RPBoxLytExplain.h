#ifndef RP_SPORTS_BOX_LYT_EXPLAIN_H
#define RP_SPORTS_BOX_LYT_EXPLAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Explanation of the controls before the first round (boxEx_00.brlyt)
 *
 * It shows one page at a time: a window with a title and pictures of the pose,
 * and a belt with the text at the bottom of the screen. RPBoxLayoutManager owns
 * it and opens the pages for RPBoxMain, which asks IsActive when to go on.
 *
 * A page closes after its time with an animation. When the player skips it,
 * Close fades it out.
 */
class RPBoxLytExplain : public RPSportsLytBase {
public:
    /**
     * @brief Pages, first for the right main hand
     */
    enum EPage {
        cPage_GuardFace,
        cPage_PunchFace,
        cPage_GuardBody,
        cPage_PunchBody,
        cPage_Dodge,
        cPage_Stance, //!< How to hold the controllers, shown first

        cPage_Left //!< Added to a page for the left main hand
    };

public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    void Open(int page, BOOL isOpen, int frame, int playMode);
    void Close(int page, BOOL isOpen);

    bool IsActive() const {
        return mIsActive;
    }

private:
    enum {
        cAnm_BeltIn,
        cAnm_BeltOut,
        cAnm_PoseIn,
        cAnm_PoseFace,   //!< Guard and punch, at the height of the face
        cAnm_PoseBody,   //!< Guard and punch, at the height of the body
        cAnm_PoseDodge,
        cAnm_PoseStance,
        cAnm_PoseOut,
        cAnmNum
    };

    enum {
        cPane_Belt,
        cPane_Pose,  //!< Window with the title and the pictures
        cPane_PoseR, //!< Pictures for the right main hand
        cPane_PoseL, //!< Pictures for the left main hand
        cPane_BeltBg0,
        cPane_BeltBg1,
        cPane_Glove, //!< Icon on the belt
        cPane_Text,  //!< Child of the belt
        cPaneNum
    };

    enum { cText_Explain, cText_Title, cTextBoxNum };

    enum EState {
        cState_Show, //!< Open, or closing with the animation
        cState_Fade, //!< Fading out after Close
    };

    void PlayInOut(BOOL isIn);
    void CalcFade();
    void Hide();

private:
    int mPage;       // at 0x1C, see EPage
    int mState;      // at 0x20, see EState
    bool mIsActive;  // at 0x24, on the screen
    bool mIsClosing; // at 0x25, playing the animation that closes the page
    f32 mTimer;      // at 0x28, frames until the next step, or -1
};

//! @}

#endif
