#ifndef RP_SPORTS_TNS_LYT_CAMERA_H
#define RP_SPORTS_TNS_LYT_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Camera icon shown over the Tennis match
 */
class RPTnsLytCamera : public RPTnsLytBase {
public:
    RPTnsLytCamera();
    virtual ~RPTnsLytCamera(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Shows the icon from the next update
     */
    void Show();
    /**
     * @brief Hides the icon from the next update
     */
    void Hide();

private:
    enum EAnm {
        EAnm_UpDown,

        EAnm_Max
    };

    enum EPane {
        EPane_Root,
        EPane_Camera,

        EPane_Max
    };

    enum {
        EFlag_Show = 1 << 0, //!< The icon should be visible
        EFlag_Open = 1 << 1, //!< The icon is visible
    };

private:
    void StartAnm(EAnm anm, EPane pane) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
        mpAnms[anm]->play();
    }

private:
    RPSysLayout* mpLayout;               // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x10
    u32 mFlags;                          // at 0x18
};

//! @}

#endif
