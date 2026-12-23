#ifndef RP_SPORTS_COMMON_LYT_BASE_H
#define RP_SPORTS_COMMON_LYT_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Every name is a guess. The
// Baseball guides and the Boxing layouts derive from it. Its header may belong
// to one of those scenes.

/**
 * @brief Base class of layouts with tables of animations, panes and text boxes
 */
class RPSportsLytBase : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPSportsLytBase() {} // at 0x8

    virtual void Create() = 0; // at 0xC
    /**
     * @brief Loads the layout. The Baseball guides use this version.
     */
    virtual void LoadResource() {} // at 0x10
    /**
     * @brief Loads the layout. The Boxing layouts use this version.
     *
     * @param pName Name of the layout file
     */
    virtual void LoadResource(const char* /* pName */) {} // at 0x14
    virtual void Reset() = 0;                             // at 0x18
    virtual void Draw() = 0;                              // at 0x1C
    virtual void Calc() = 0;                              // at 0x20
    virtual void Exit() = 0;                              // at 0x24

protected:
    /**
     * @brief Plays an animation once from the start
     */
    void PlayAnm(u16 anm, u16 pane) {
        mpLayout->unbindAnmObj(mppAnms[anm]);
        mppAnms[anm]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
        mppAnms[anm]->setRate(1.0f);
        mppAnms[anm]->play();
        RPSysLayout::bindAnmObjToPane(mppAnms[anm], mppPanes[pane]);
        mLength = mppAnms[anm]->getEndFrame() - mppAnms[anm]->getStartFrame();
    }

    /**
     * @brief Plays an animation once from the end to the start
     */
    void PlayAnmReverse(u16 anm, u16 pane) {
        mpLayout->unbindAnmObj(mppAnms[anm]);
        mppAnms[anm]->setRate(-1.0f);
        mppAnms[anm]->playFromEnd();
        mppAnms[anm]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
        RPSysLayout::bindAnmObjToPane(mppAnms[anm], mppPanes[pane]);
        mLength = mppAnms[anm]->getEndFrame() - mppAnms[anm]->getStartFrame();
    }

    /**
     * @brief Shows one frame of an animation
     */
    void SetAnmFrame(u16 anm, u16 pane, u32 frame) {
        mLength = 0;
        mpLayout->unbindAnmObj(mppAnms[anm]);
        mppAnms[anm]->setRate(0.0f);
        mppAnms[anm]->setFrame(frame);
        RPSysLayout::bindAnmObjToPane(mppAnms[anm], mppPanes[pane]);
    }

    void SetPaneVisible(u16 pane, bool visible) {
        mppPanes[pane]->SetVisible(visible);
    }

protected:
    RPSysLayout* mpLayout;          // at 0x4
    RPSysLytAnmObj** mppAnms;       // at 0x8
    nw4r::lyt::Pane** mppPanes;     // at 0xC
    RPSysLytTextBox** mppTextBoxes; // at 0x10
    bool mIsVisible;                // at 0x14, not used in Baseball
    int mLength;                    // at 0x18, frames of the last animation
};

//! @}

#endif
