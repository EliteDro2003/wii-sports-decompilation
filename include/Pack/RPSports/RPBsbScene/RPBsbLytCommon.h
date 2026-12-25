#ifndef RP_SPORTS_BSB_LYT_COMMON_H
#define RP_SPORTS_BSB_LYT_COMMON_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Speed of a pitch and distance of a hit
 * @details RPBsbSequenceVs and RPBsbSequenceHomerun each own one. RPBsbSpeed2D
 * shows the kind and the speed of a pitch with it, and RPBsbFeet2D the distance
 * of a hit in the home run training. The match has no distance.
 *
 * Every text has two text boxes, which always get the same text. The first one
 * is the shadow: dark, half transparent and a little lower to the right.
 */
class RPBsbLytCommon : public RPUtlLyt {
public:
    // Each animation shows its part of the layout, or hides it in reverse
    enum { EAnm_Speed, EAnm_Feet, EAnm_Max };

    enum {
        EPane_Speed0,
        EPane_Speed1,
        EPane_Feet0,
        EPane_Feet1,
        EPane_BallName0,
        EPane_BallName1,
        EPane_SpeedUnit0,
        EPane_SpeedUnit1,
        EPane_FeetUnit0,
        EPane_FeetUnit1,
        EPane_Max
    };

public:
    RPBsbLytCommon();
    virtual ~RPBsbLytCommon(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void ShowSpeed(int speed, bool fast);
    void HideSpeed();
    void SetFeet(int feet);

    void SetBallName(u32 group, u32 idx);
    void SetSpeedUnit(u32 group, u32 idx);
    void SetFeetUnit(u32 group, u32 idx);

    void ShowFeet();
    void HideFeet();

private:
    void SetSpeed(int speed, const u32& rColor) DECOMP_DONT_INLINE;

private:
    f32 unk2C; // at 0x2C, set to 0, never read
};

//! @}

#endif
