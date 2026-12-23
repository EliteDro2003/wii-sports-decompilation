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

    // TODO: The overrides are not known yet.

    /**
     * @param time Frames until the layout closes
     */
    void Show(RPBsbBatter* pBatter, f32 time);

private:
    f32 unk2C;  // at 0x2C
    int unk30;  // at 0x30
    int unk34;  // at 0x34
    bool unk38; // at 0x38
    bool unk39; // at 0x39
};

//! @}

#endif
