#ifndef RP_SPORTS_BSB_LYT_AREA_HIT_H
#define RP_SPORTS_BSB_LYT_AREA_HIT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Balls and points of the hit-the-area training
 */
class RPBsbLytAreaHit : public RPUtlLyt {
public:
    RPBsbLytAreaHit();
    virtual ~RPBsbLytAreaHit(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28

    void StartIn();
    void StartOut();

    /**
     * @brief Turns a ball off
     */
    void PlayOff(int idx);
    /**
     * @brief Marks a ball with its result
     *
     * @param idx Ball index
     * @param type Result (0 = none, 1 to 3 = area)
     */
    void PlayHit(int idx, int type);

private:
    f32 unk2C; // at 0x2C
};

//! @}

#endif
