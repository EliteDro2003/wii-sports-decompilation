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
 * @brief Caption before a serve in a Tennis match, such as "Match Point"
 *
 * @details RPTnsLayoutManager owns it. RPTnsSequenceVs shows the caption after
 * a point, and again after a fault. It closes by itself after a while, or as
 * soon as the server tosses the ball.
 */
class RPTnsLytText : public RPTnsLytBase {
public:
    /**
     * @brief Captions. The value is the index of the message in MESSAGE_GROUP
     */
    enum EText {
        EText_Deuce,
        EText_GamePoint,  //!< The server can win the game
        EText_BreakPoint, //!< The other team can win the game
        EText_MatchPoint,
    };

public:
    RPTnsLytText();
    virtual ~RPTnsLytText(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    void Show(EText text);
    void Hide();
    bool IsClosed();

private:
    enum EAnm {
        EAnm_In,
        EAnm_Out,

        EAnm_Max
    };

    enum EPane {
        EPane_Root,
        EPane_TextOnly, //!< Text without icons
        EPane_TextIcon, //!< Text above two player icons, never shown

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
    //! Start value of the timer (frames). It runs after the in animation, and
    //! the caption closes when it goes below 0
    static const int SHOW_FRAMES = 80;

    RPSysLayout* mpLayout;                  // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];       // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0x14
    RPSysLytTextBox* mpTexts[TEXT_BOX_MAX]; // at 0x20
    u32 mFlags;                             // at 0x28
    s32 mTimer; // at 0x2C, see SHOW_FRAMES
};

//! @}

#endif
