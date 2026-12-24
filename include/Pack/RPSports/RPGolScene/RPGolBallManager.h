#ifndef RP_SPORTS_GOL_BALL_MANAGER_H
#define RP_SPORTS_GOL_BALL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBalloon.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the golf balls and their balloons
 * @details Every player has a ball. Only the ball of the current player moves.
 * The other balls lie where they stopped, with a balloon above that shows whose
 * ball it is. On the green a marker replaces them.
 */
class RPGolBallManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolBallManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void SubCalc(BOOL last);
    void Calc();
    void CalcModel();
    void SetupShot();

    void DrawShadow();
    void KeepBalloons();
    void UpdateBalloonSides();

    // NOTE: Name is a guess.
    RPGolBall* GetBall(int i) {
        return &mBalls[i];
    }
    RPGolBall* GetCurrentBall() const {
        return mpCurrentBall;
    }

private:
    virtual ~RPGolBallManager(); // at 0x8

    RPGolBallManager();

    RPGolBall mBalls[4];      // at 0x4, by player
    RPGolBall* mpCurrentBall; // at 0x6B4, ball of the current player
    RPGolBalloon* mpBalloons; // at 0x6B8, array of 4, by player

    static RPGolBallManager* spInstance;
};

//! @}

#endif
