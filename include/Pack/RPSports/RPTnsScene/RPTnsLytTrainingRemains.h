#ifndef RP_SPORTS_TNS_LYT_TRAINING_REMAINS_H
#define RP_SPORTS_TNS_LYT_TRAINING_REMAINS_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Counter of what is left in the Tennis training games
 */
class RPTnsLytTrainingRemains : public RPTnsLytBase {
public:
    RPTnsLytTrainingRemains();
    virtual ~RPTnsLytTrainingRemains(); // at 0x8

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
     * @brief Sets the number left, and animates the counter if it changed
     */
    void SetRemains(s32 remains);

private:
    enum EAnm {
        EAnm_Blink,
        EAnm_In0,
        EAnm_In1,

        EAnm_Max
    };

    enum EPane {
        EPane_Remains,
        EPane_Label,

        EPane_Max
    };

    enum EText {
        EText_Number0,
        EText_Number1,
        EText_Label0,
        EText_Label1,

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
    //! Maximum length of the number string
    static const int REMAINS_STR_MAX = 128;

    RPSysLayout* mpLayout;                // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];     // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max];  // at 0x18
    RPSysLytTextBox* mpTexts[EText_Max];  // at 0x20
    u32 mFlags;                           // at 0x30
    s32 mRemains;                           // at 0x34
    wchar_t mRemainsStr[REMAINS_STR_MAX];     // at 0x38
};

//! @}

#endif
