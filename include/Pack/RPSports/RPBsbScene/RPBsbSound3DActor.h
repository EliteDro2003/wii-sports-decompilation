#ifndef RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#define RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds that have a position in the stadium
 * @details The balls and the avatars have one each, and move it with them. It
 * can play four sounds at once. The IDs are in rp_Bsb_sound.h.
 */
class RPBsbSound3DActor : public TRPSndStopObject<4> {
public:
    virtual ~RPBsbSound3DActor() {} // at 0x40

    void StartBound(int attribute, f32 volume);
    void HoldRoll(u32 id, f32 volume);
    void StartBall(u32 id, f32 volume, u32 remoteFlag);
    void StartPlayer(u32 id, f32 volume, u32 remoteFlag);
};

//! @}

#endif
