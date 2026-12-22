#ifndef RP_SPORTS_TNS_REPLAY_H
#define RP_SPORTS_TNS_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlReplay.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Recorder of the players and the balls for the replay of a point
 */
class RPTnsReplay : public RPUtlMotionRecorder {
public:
    RPTnsReplay();

    virtual void ApplyKey(u16 id, const Mtx mtx, u32 data); // at 0x8
    virtual void VF_0xC();                                  // at 0xC

    /**
     * @brief Starts the replay a number of keys before the end
     */
    void Start(int keyNum);
    /**
     * @brief Records or plays a frame
     */
    void Calc();

private:
    f32 unk2C; // at 0x2C
    f32 unk30; // at 0x30
};

//! @}

#endif
