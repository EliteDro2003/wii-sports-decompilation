#ifndef RP_SPORTS_BSB_LYT_GUIDE_H
#define RP_SPORTS_BSB_LYT_GUIDE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pictures with a text that explain how to play (bblGuide_00)
 * @details RPBsbSequenceBase::Guide2D owns it and shows one or two pages, one
 * after the other. A page has a title and two parts, and each part has a
 * picture with its own title and text. Batting explains how to hold the remote
 * and how to swing. Pitching explains the throw and the breaking balls.
 *
 * Right and Left are the side of the screen on which the picture is. The
 * sequence uses Left when the batter is left-handed.
 */
class RPBsbLytGuide : public RPSportsLytBase {
public:
    /**
     * @brief Page of the guide
     */
    enum EPage {
        EPage_BatRight,
        EPage_PitchRight,
        EPage_BatLeft,
        EPage_PitchLeft,
    };

public:
    virtual ~RPBsbLytGuide(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x18
    virtual void Draw();         // at 0x1C
    virtual void Calc();         // at 0x20
    virtual void Exit();         // at 0x24

    void Start(int page, int frames);
    void End();

    bool IsShown() const {
        return mIsShown;
    }

private:
    /**
     * @brief Index in mppAnms
     */
    enum {
        cAnm_TitleIn,
        cAnm_TitleOut,
        cAnm_GuideIn,
        cAnm_GuideOut,
        cAnm_PictureR, //!< One picture per frame
        cAnm_PictureL, //!< One picture per frame
        cAnm_BgIn,
        cAnm_BgOut,
        cAnmNum
    };

    /**
     * @brief Index in mppPanes
     */
    enum {
        cPane_Title,
        cPane_PictureR,
        cPane_PictureL,
        cPane_Bg,
        cPane_TitleBg0,
        cPane_TitleBg1,
        cPane_TitleText,
        cPaneNum
    };

    /**
     * @brief Index in mppTextBoxes
     */
    enum {
        cText_Title,
        cText_TitleShadow,
        cText_PictureTitleR,
        cText_PictureTitleL,
        cText_Explain,
        cTextBoxNum
    };

    /**
     * @brief Values of mStep
     */
    enum EStep {
        cStep_None,
        cStep_TitleIn, //!< The title and the first part come in
        cStep_Hold0,
        cStep_Out0, //!< The first part goes out
        cStep_In1,  //!< The second part comes in
        cStep_Hold1,
        cStep_Out1, //!< The title and the second part go out
        cStep_Fade, //!< Everything fades out, see End
    };

    void SetPicture();
    void CalcFade();
    void StartIn();
    void StartOut();
    void StartTitleOut();

private:
    RPSysMessage* mpMessage; // at 0x1C
    int mPage;               // at 0x20, EPage
    int mStep;               // at 0x24, EStep
    bool mIsShown;           // at 0x28
    bool mIsEnd;             // at 0x29, leave out the second part
    f32 mTimer;              // at 0x2C, frames until the next step
    f32 mHold;               // at 0x30, frames to hold each part
};

//! @}

#endif
