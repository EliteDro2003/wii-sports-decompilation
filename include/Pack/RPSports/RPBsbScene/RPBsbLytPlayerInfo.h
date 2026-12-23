#ifndef RP_SPORTS_BSB_LYT_PLAYER_INFO_H
#define RP_SPORTS_BSB_LYT_PLAYER_INFO_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatter;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Layout that introduces the next batter
 */
class RPBsbLytPlayerInfo : public RPUtlLyt {
public:
    RPBsbLytPlayerInfo();
    virtual ~RPBsbLytPlayerInfo(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28

    /**
     * @param time Frames until the layout closes
     */
    void Show(RPBsbBatter* pBatter, f32 time);

private:
    void SetBatter(RPBsbBatter* pBatter);
    /**
     * @brief Lights the LED of the remote that the batter uses
     */
    void CalcLed();

private:
    f32 mTimer;       // at 0x2C
    int mStep;        // at 0x30
    int mPlayer;      // at 0x34
    bool mIsCpu;      // at 0x38
    bool mIsFirstBat; // at 0x39
};

//! @}

#endif
