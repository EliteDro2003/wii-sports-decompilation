#ifndef RP_SPORTS_GOL_SEQUENCE_DEBUG_H
#define RP_SPORTS_GOL_SEQUENCE_DEBUG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sequence of the test mode, which repeats one shot
 */
class RPGolSequenceDebug : public RPGolDebugObject {
public:
    /**
     * @brief Shows the name of the course
     */
    class Start : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Waits for the shot and its end
     */
    class Shot : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the length of a shot into the cup
     */
    class CupIn : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the length of the shot, then the rest to the cup
     */
    class Distance : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Stops the ball and repeats the shot
     */
    class Retry : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
public:
    Start mStart;       // at 0x4
    Shot mShot;         // at 0x18
    CupIn mCupIn;       // at 0x2C
    Distance mDistance; // at 0x40
    Retry mRetry;       // at 0x54
};

//! @}

#endif
