#ifndef RP_SPORTS_TNS_SOUND_H
#define RP_SPORTS_TNS_SOUND_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>
#include <Pack/RPAudio/RPSndStopObject.h>

#include <nw4r/snd.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for this class. It is named after its unit.
// All member names are guesses.

/**
 * @brief Sounds of one Tennis player or ball
 */
class RPTnsSound : public RPSndStopObject {
public:
    RPTnsSound() {
        mStepNum = 0;
        mIsAltStepLeft = FALSE;
        mIsAltStepRight = FALSE;
    }

    virtual ~RPTnsSound() {} // at 0x40

    /**
     * @brief Plays one of the footstep sounds
     *
     * @param player Player number
     * @param type Which of the two sets of footsteps to use
     * @param volume Volume
     */
    void PlayStep(int player, int type, f32 volume);

    /**
     * @brief Plays a sound of a player
     */
    void PlayPlayer(u32 id, int player, f32 volume);

    /**
     * @brief Plays a racket sound of a player
     */
    void PlayRacket(u32 id, int player, f32 volume);

    /**
     * @brief Plays a sound of the ball
     *
     * @param id Sound ID
     * @param view View that hears the sound
     * @param volume Volume
     * @param x Horizontal position on the screen (-1 to 1)
     */
    void PlayBall(u32 id, int view, f32 volume, f32 x);

private:
    static f32 CalcBallPan(int view, f32 x);

private:
    int mStepNum;         // at 0x84
    BOOL mIsAltStepLeft;  // at 0x88
    BOOL mIsAltStepRight; // at 0x8C
};

/**
 * @brief Sound actor for sounds without a position
 */
class RPTnsSystemSound : public TRPSndActor2D<3, 3> {
public:
    RPTnsSystemSound() : TRPSndActor2D<3, 3>(1) {}
    virtual ~RPTnsSystemSound() {} // at 0x8

    /**
     * @brief Plays a sound
     */
    void Play(u32 id);
};

//! @}

#endif
