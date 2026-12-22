#ifndef RP_SPORTS_TNS_CTRL_PLAYER_H
#define RP_SPORTS_TNS_CTRL_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsAccAnalyzer;
class RPTnsAccAnalyzerServe;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Controls a player with the Wii Remote
 */
class RPTnsCtrlPlayer : public RPTnsCtrl {
public:
    RPTnsCtrlPlayer();
    virtual ~RPTnsCtrlPlayer(); // at 0x8

    virtual void Reset();   // at 0xC
    virtual void PreCalc(); // at 0x14
    virtual void Calc();    // at 0x1C

    virtual void OnServe(RPTnsBall* pBall);     // at 0x20
    virtual void OnHit(RPTnsBall* pBall);       // at 0x24
    virtual void OnSwing(RPTnsBall* pBall);     // at 0x28
    virtual void OnEnemyShot();                 // at 0x2C

    // RPTnsAccAnalyzer calls these

    /**
     * @brief Forgets the spin of the last swing
     */
    void OnSwingStart();
    /**
     * @brief Starts the swing of the player
     */
    void OnSwingSide(int side);
    /**
     * @brief Sets the spin of the ball from the whole swing
     */
    void OnSwingEnd();

private:
    void Rumble();
    void SetSpin(RPTnsBall* pBall, f32 spin);

private:
    RPTnsAccAnalyzer* mpAnalyzer;           // at 0xC
    RPTnsAccAnalyzerServe* mpAnalyzerServe; // at 0x10
    int mTossTime;                          // at 0x14, frames after a toss
    RPTnsBall* mpBall;                      // at 0x18, last ball hit
    f32 mSpin;                              // at 0x1C
};

//! @}

#endif
