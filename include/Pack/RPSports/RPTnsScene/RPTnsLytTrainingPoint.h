#ifndef RP_SPORTS_TNS_LYT_TRAINING_POINT_H
#define RP_SPORTS_TNS_LYT_TRAINING_POINT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Point counter of the Tennis training games
 */
class RPTnsLytTrainingPoint : public RPTnsLytBase {
public:
    RPTnsLytTrainingPoint();
    virtual ~RPTnsLytTrainingPoint(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Starts showing the layout
     */
    void Show();
    /**
     * @brief Starts hiding the layout
     */
    void Hide();
    /**
     * @brief Sets the number of points, and animates the counter if it changed
     */
    void SetPoint(s32 point);

private:
    enum EAnm {
        EAnm_In,

        EAnm_Max
    };

    enum EPane {
        EPane_Point,

        EPane_Max
    };

    enum EText {
        EText_Number0,
        EText_Number1,
        EText_Singular0,
        EText_Singular1,
        EText_Plural0,
        EText_Plural1,

        EText_Max
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
    };

private:
    // Not const: MWCC would then load the flags again in OnUpdate
    bool IsClosed() {
        return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
    }

    void StartAnm(EAnm anm, EPane pane) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
        mpAnms[anm]->play();
    }

private:
    //! Maximum length of the point string
    static const int POINT_STR_MAX = 128;

    RPSysLayout* mpLayout;                // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];     // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max];  // at 0x10
    RPSysLytTextBox* mpTexts[EText_Max];  // at 0x14
    u32 mFlags;                           // at 0x2C
    s32 mPoint;                           // at 0x30
    wchar_t mPointStr[POINT_STR_MAX];     // at 0x34
};

//! @}

#endif
