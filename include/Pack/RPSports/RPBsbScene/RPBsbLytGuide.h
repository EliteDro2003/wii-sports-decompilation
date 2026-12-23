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
 * @brief Pictures that explain how to bat (bblGuide_00)
 * @details Each page has two parts: the grip and the swing.
 */
class RPBsbLytGuide : public RPSportsLytBase {
public:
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

    /**
     * @brief Shows a page
     *
     * @param frames Length of the page in frames, or -1
     */
    void Start(int page, int frames);
    /**
     * @brief Hides the page early
     */
    void End();

    bool IsShown() const {
        return mIsShown;
    }

private:
    enum {
        cAnm_TitleIn,
        cAnm_TitleOut,
        cAnm_GuideIn,
        cAnm_GuideOut,
        cAnm_PictureR,
        cAnm_PictureL,
        cAnm_BgIn,
        cAnm_BgOut,
        cAnmNum
    };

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

    enum { cTextBoxNum = 5 };

    enum EStep {
        cStep_None,
        cStep_TitleIn,
        cStep_Hold0,
        cStep_Out0,
        cStep_In1,
        cStep_Hold1,
        cStep_Out1,
        cStep_Fade,
    };

    void SetPicture();
    void CalcFade();
    void StartIn();
    void StartOut();
    void StartTitleOut();

private:
    RPSysMessage* mpMessage; // at 0x1C
    int mPage;               // at 0x20
    int mStep;               // at 0x24
    bool mIsShown;           // at 0x28
    bool mIsEnd;             // at 0x29
    f32 mTimer;              // at 0x2C, frames until the next step
    f32 mHold;               // at 0x30, frames to hold each part
};

//! @}

#endif
