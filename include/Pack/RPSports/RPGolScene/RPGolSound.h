#ifndef RP_SPORTS_GOL_SOUND_H
#define RP_SPORTS_GOL_SOUND_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>
#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sounds of the golf ball and the clubs
 */
class RPGolSound : public RPSndStopObject {
public:
    RPGolSound() {}
    virtual ~RPGolSound() {} // at 0x40

    /**
     * @brief Starts a sound of a swing of the club
     *
     * @param id Sound ID
     * @param power Power of the swing (0-1)
     */
    void StartSwing(u32 id, f32 power);
    /**
     * @brief Starts the sounds of the club that hits the ball
     *
     * @param attr Ground attribute
     * @param power Power of the shot (0-1)
     */
    void StartShot(int attr, f32 power);
    /**
     * @brief Holds the sound of the ball that rolls
     *
     * @param attr Ground attribute
     * @param volume Volume (0-1)
     */
    void HoldRoll(u16 attr, f32 volume);
    /**
     * @brief Starts the sound of the ball that lands
     *
     * @param attr Ground attribute
     * @param power Strength of the impact (0-1)
     */
    void StartBound(int attr, f32 power);
};

/**
 * @brief Sounds of a golf player, without a position
 */
class RPGolSystemSound : public TRPSndActor2D<5, 5> {
public:
    RPGolSystemSound() : TRPSndActor2D<5, 5>(1) {}
    virtual ~RPGolSystemSound() {} // at 0x8

    /**
     * @brief Holds the sound with ID 0x67
     *
     * @param var0 Value of the first sequence variable
     * @param var1 Value of the second sequence variable
     */
    void HoldSeq(int var0, int var1);
    /**
     * @brief Starts a sound in a free handle
     */
    void Start(u32 id);
};

//! @}

#endif
