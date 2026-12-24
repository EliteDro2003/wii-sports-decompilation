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
 *
 * @details With a split screen, a sound comes from the side of the view that it
 * belongs to.
 */
class RPTnsSound : public RPSndStopObject {
public:
    RPTnsSound() {
        mStepNum = 0;
        mIsAltStepLeft = FALSE;
        mIsAltStepRight = FALSE;
    }

    virtual ~RPTnsSound() {} // at 0x40

    void PlayStep(int player, int type, f32 volume);
    void PlayPlayer(u32 id, int player, f32 volume);
    void PlayRacket(u32 id, int player, f32 volume);
    void PlayBall(u32 id, int view, f32 volume, f32 x);

private:
    static f32 CalcBallPan(int view, f32 x);

private:
    int mStepNum;         // at 0x84
    BOOL mIsAltStepLeft;  // at 0x88
    BOOL mIsAltStepRight; // at 0x8C
};

/**
 * @brief Sounds without a position that go on for a while, like the crowd
 *
 * @details RPTnsMain owns it.
 */
class RPTnsSystemSound : public TRPSndActor2D<3, 3> {
public:
    RPTnsSystemSound() : TRPSndActor2D<3, 3>(1) {}
    virtual ~RPTnsSystemSound() {} // at 0x8

    void Play(u32 id);
};

//! @}

#endif
