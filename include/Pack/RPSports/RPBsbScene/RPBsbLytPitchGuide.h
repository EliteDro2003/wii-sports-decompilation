#ifndef RP_SPORTS_BSB_LYT_PITCH_GUIDE_H
#define RP_SPORTS_BSB_LYT_PITCH_GUIDE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Picture with the text "Swing to pitch." (bblGuide_01)
 * @details RPBsbSequenceBase::PitchGuide2D owns it. The picture fades in, stays
 * for a given time or until End, and fades out.
 */
class RPBsbLytPitchGuide : public RPSportsLytBase {
public:
    virtual ~RPBsbLytPitchGuide(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x18
    virtual void Draw();         // at 0x1C
    virtual void Calc();         // at 0x20
    virtual void Exit() {}       // at 0x24

    void Start(int type, int frames);
    void End(int type);

    bool IsShown() const {
        return mIsShown;
    }

private:
    enum { cAnmNum = 1, cPaneNum = 1, cTextBoxNum = 0 };

    /**
     * @brief Values of mStep
     */
    enum EStep { cStep_None, cStep_In, cStep_Hold, cStep_Out };

private:
    int mType;     // at 0x1C, see Start
    int mStep;     // at 0x20, EStep
    bool mIsShown; // at 0x24
    int mTimer;    // at 0x28, frames until the next step, -1 without an end
    int mHold;     // at 0x2C, frames to hold the picture, -1 until End
};

//! @}

#endif
