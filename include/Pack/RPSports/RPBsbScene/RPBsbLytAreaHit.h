#ifndef RP_SPORTS_BSB_LYT_AREA_HIT_H
#define RP_SPORTS_BSB_LYT_AREA_HIT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Balls and points of the training with a target area
 * @details RPBsbSequenceUchiwake owns it, and RPBsbAreaHit2D controls it. There
 * is one ball for each of the 10 pitches. Each turns off when it is pitched,
 * and then shows the points of the hit.
 *
 * The balls have the indices 0 to 9. The last pitch has index 0.
 */
class RPBsbLytAreaHit : public RPUtlLyt {
public:
    RPBsbLytAreaHit();
    virtual ~RPBsbLytAreaHit(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void StartIn();
    void StartOut();

    void PlayOff(int idx);
    void PlayHit(int idx, int type);

private:
    f32 unk2C; // at 0x2C, set to 0, never read
};

//! @}

#endif
