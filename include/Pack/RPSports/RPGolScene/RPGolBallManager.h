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
 * @brief Owner of the golf balls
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
    /**
     * @brief Moves the balls by one step (four per frame)
     *
     * @param last Whether this is the last step of the frame
     */
    void SubCalc(BOOL last);
    void Calc();
    /**
     * @brief Updates the models (also while the game is stopped)
     */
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

    RPGolBall mBalls[4];      // at 0x4
    RPGolBall* mpCurrentBall; // at 0x6B4
    RPGolBalloon* mpBalloons; // at 0x6B8, array

    static RPGolBallManager* spInstance;
};

//! @}

#endif
