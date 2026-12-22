#ifndef RP_SPORTS_TNS_SERVER_ICON_2D_H
#define RP_SPORTS_TNS_SERVER_ICON_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsPlayer;

// NOTE: Only the class name RPTnsServerIcon2D is official (from the unit name).
// The other names are guesses.

/**
 * @brief Icon above the serving player, in one view
 */
class RPTnsServerIcon2DItem : public RPTnsLytBase {
public:
    RPTnsServerIcon2DItem();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Resets the icon and attaches it to a player
     *
     * @param pPlayer Player to follow
     * @param viewNo View number
     * @param mark Index of the text in the icon
     */
    inline void Setup(RPTnsPlayer* pPlayer, int viewNo, int mark);

    void Show() {
        mFlags |= EFlag_Show;
    }
    void Hide() {
        mFlags &= ~EFlag_Show;
    }

    void SetPool(RPTnsObjPool<RPTnsServerIcon2DItem>* pPool) {
        mpPool = pPool;
    }

private:
    enum {
        EFlag_Show = 1 << 0,     //!< The icon should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
    };

    RPSysLayout* mpLayout;                       // at 0x8
    RPSysLytAnmObj* mpAnmPoint;                  // at 0xC
    RPSysLytAnmObj* mpAnmOut;                    // at 0x10
    RPSysLytAnmObj* mpAnmIn;                     // at 0x14
    nw4r::lyt::Pane* mpPaneRoot;                 // at 0x18
    nw4r::lyt::Pane* mpPaneWindow;               // at 0x1C
    nw4r::lyt::Pane* mpPaneMark;                 // at 0x20
    nw4r::lyt::Pane* mpPaneText;                 // at 0x24
    RPSysLytTextBox* mpText;                     // at 0x28
    RPTnsPlayer* mpPlayer;                       // at 0x2C
    int mViewNo;                                 // at 0x30
    u32 mFlags;                                  // at 0x34
    RPTnsObjPool<RPTnsServerIcon2DItem>* mpPool; // at 0x38
};

/**
 * @brief Icons that mark the serving player
 */
class RPTnsServerIcon2D : public RPTnsLytBase {
public:
    RPTnsServerIcon2D();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Shows an icon above a player in every view
     *
     * @param pPlayer Player to follow
     * @param mark Index of the text in the icon
     */
    void Show(RPTnsPlayer* pPlayer, int mark);
    /**
     * @brief Hides every icon
     */
    void Hide();

private:
    static const int ITEM_MAX = 4;

    RPTnsObjPool<RPTnsServerIcon2DItem>* mpPool; // at 0x8
};

//! @}

#endif
