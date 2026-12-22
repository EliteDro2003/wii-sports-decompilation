#ifndef RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#define RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Plays the sounds that have a position
 */
class RPBsbSound3DActor : public TRPSndObject<4> {
public:
    RPBsbSound3DActor()
        : TRPSndObject<4>(RPSndAudioMgr::GetInstance()->getPlayer(),
                          *smCommon3DManager[0]) {}

    // TODO: The functions are not named yet
};

//! @}

#endif
