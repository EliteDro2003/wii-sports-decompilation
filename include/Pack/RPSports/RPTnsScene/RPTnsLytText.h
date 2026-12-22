#ifndef RP_SPORTS_TNS_LYT_TEXT_H
#define RP_SPORTS_TNS_LYT_TEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Text captions of the Tennis match
 */
class RPTnsLytText : public RPTnsLytBase {
public:
    /**
     * @brief Caption type (message index in group 0x5295)
     */
    enum EText {
        EText_0,
        EText_1,
        EText_2,
        EText_3,
    };

public:
    RPTnsLytText();
    virtual ~RPTnsLytText(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Shows a caption and plays its sound
     */
    void Show(EText text);
    /**
     * @brief Starts hiding the caption
     */
    void Hide();
    /**
     * @brief Tests whether the caption is fully hidden
     */
    bool IsClosed();

private:
    enum EAnm {
        EAnm_In,
        EAnm_Out,

        EAnm_Max
    };

    enum EPane {
        EPane_Root,
        EPane_TextOnly,
        EPane_TextIcon,

        EPane_Max
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
    };

private:
    void StartAnm(EAnm anm, EPane pane) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
        mpAnms[anm]->play();
    }

private:
    //! Number of text boxes (text and shadow)
    static const int TEXT_BOX_MAX = 2;
    //! How long a caption stays open, in frames
    static const int SHOW_FRAMES = 80;

    RPSysLayout* mpLayout;                  // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];       // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0x14
    RPSysLytTextBox* mpTexts[TEXT_BOX_MAX]; // at 0x20
    u32 mFlags;                             // at 0x28
    s32 mTimer;                             // at 0x2C
};

//! @}

#endif
