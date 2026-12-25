#ifndef RP_SPORTS_BSB_LYT_HOMERUN_H
#define RP_SPORTS_BSB_LYT_HOMERUN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Ten balls that show the results of the home run training
 * (bblHomerun_00)
 * @details RPBsbSequenceHomerun owns it and RPBsbHomerun2D controls it. The
 * balls are in two rows at the upper left. A ball goes out when it is pitched,
 * and a home run puts a mark on it.
 *
 * The index of a ball is the number of balls that are left after it: 9 for the
 * first ball and 0 for the last one.
 */
class RPBsbLytHomerun : public RPUtlLyt {
public:
    RPBsbLytHomerun();
    virtual ~RPBsbLytHomerun(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void StartIn();
    void StartOut();

    void PlayOff(int idx);
    void PlayHit(int idx);
    void PlayBigHit(int idx);

private:
    f32 unk2C; // at 0x2C, set to 0 and never read
};

//! @}

#endif
