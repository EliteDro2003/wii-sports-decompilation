#ifndef RP_SPORTS_TNS_NAME_ICON_2D_H
#define RP_SPORTS_TNS_NAME_ICON_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsNameIcon2D;
class RPTnsPlayer;

// NOTE: Only the class name RPTnsNameIcon2D is official (from the unit name).
// The other names are guesses.

/**
 * @brief Mii icon, name and controller number above one player
 *
 * @details RPTnsNameIcon2D owns one per player. Show and Hide start an
 * animation. The icon follows the player until the end of the out animation.
 */
class RPTnsNameIcon2DItem : public RPTnsLytBase {
public:
    RPTnsNameIcon2DItem() : mFlags(0) {}

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Shows the icon above a player
     *
     * @param viewNo View number
     * @param pPlayer Player to follow
     */
    void Show(int viewNo, RPTnsPlayer* pPlayer) {
        mViewNo = viewNo;
        mpPlayer = pPlayer;
        mFlags |= EFlag_Show;
    }
    void Hide() {
        mFlags &= ~EFlag_Show;
    }

    RPTnsPlayer* GetPlayer() const {
        return mpPlayer;
    }

    void SetParent(RPTnsNameIcon2D* pParent) {
        mpParent = pParent;
    }

private:
    //! Number of lights that show the controller number
    static const int INDI_MAX = 4;
    //! Number of panes with the color of the player
    static const int COLOR_MAX = 3;

    enum EAnm {
        EAnm_IndiOff,
        EAnm_IndiOn,
        EAnm_In,
        EAnm_Out,

        EAnm_Max
    };

    enum EPane {
        EPane_Root,
        EPane_Name,
        EPane_Indi,
        EPane_IndiRoot = EPane_Indi + INDI_MAX,
        EPane_Color,
        EPane_Icon = EPane_Color + COLOR_MAX,

        EPane_Max
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The icon should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
    };

private:
    // MATCH: Not const. Otherwise OnUpdate loads the flags again.
    bool IsClosed() {
        return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
    }

    void BindAnm(EAnm anm, int pane) {
        mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
    }

private:
    RPSysLayout* mpLayout;               // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x1C
    RPSysLytTextBox* mpTexts[2];         // at 0x48, shadow and text
    int mViewNo;                         // at 0x50
    RPTnsPlayer* mpPlayer;               // at 0x54
    u32 mFlags;                          // at 0x58
    RPTnsNameIcon2D* mpParent;           // at 0x5C
};

/**
 * @brief Mii icons and names above the players
 *
 * @details RPTnsLayoutManager owns it, only in a match. RPTnsSequenceVs shows
 * it before a serve, and hides it when the server tosses the ball.
 */
class RPTnsNameIcon2D : public RPTnsLytBase {
public:
    RPTnsNameIcon2D();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    void Show();
    void Hide();

    void ClearWaitTime() {
        mWaitTime = 0;
    }

    void SetClamp(BOOL isClamp) {
        mIsClamp = isClamp;
    }
    BOOL IsClamp() const {
        return mIsClamp;
    }

private:
    static const int ITEM_MAX = 4;

    RPTnsNameIcon2DItem* mpItems[ITEM_MAX]; // at 0x8
    //! Frames in which Show does nothing. It is never set above 0, so it never
    //! blocks Show
    int mWaitTime; // at 0x18
    BOOL mIsClamp; // at 0x1C, whether to keep the icons on the screen
};

//! @}

#endif
