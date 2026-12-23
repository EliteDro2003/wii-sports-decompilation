#ifndef RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#define RP_SPORTS_BSB_SOUND_3D_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds that have a position
 */
class RPBsbSound3DActor : public TRPSndStopObject<4> {
public:
    virtual ~RPBsbSound3DActor() {} // at 0x40

    /**
     * @brief Plays the sound of the ball hitting something
     *
     * @param attribute Collision attribute of what the ball hits
     * @param volume Volume from 0 to 1
     */
    void StartBound(int attribute, f32 volume);
    /**
     * @brief Holds the sound of a rolling ball
     *
     * @param volume Volume from 0 to 1, silent below 0.25
     */
    void HoldRoll(u32 id, f32 volume);
    /**
     * @brief Plays a sound of the ball
     *
     * @param remoteFlag Remote speakers to use
     */
    void StartBall(u32 id, f32 volume, u32 remoteFlag);
    /**
     * @brief Plays a sound of a player
     *
     * @param remoteFlag Remote speakers to use
     */
    void StartPlayer(u32 id, f32 volume, u32 remoteFlag);
};

//! @}

#endif
