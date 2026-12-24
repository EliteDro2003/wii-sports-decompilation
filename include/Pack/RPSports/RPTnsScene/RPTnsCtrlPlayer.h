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
 *
 * @details RPTnsAccAnalyzer finds the swings and calls OnSwingStart,
 * OnSwingSide and OnSwingEnd. The swing of the player starts in OnSwingSide. The
 * ball gets its spin from the whole movement, which can end after the hit.
 * RPTnsAccAnalyzerServe finds the toss of a serve.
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

    void OnSwingStart();
    void OnSwingSide(int side);
    void OnSwingEnd();

private:
    void Rumble();
    void SetSpin(RPTnsBall* pBall, f32 spin);

private:
    RPTnsAccAnalyzer* mpAnalyzer;           // at 0xC
    RPTnsAccAnalyzerServe* mpAnalyzerServe; // at 0x10
    int mTossTime;     // at 0x14, frames until a swing can hit the tossed ball
    RPTnsBall* mpBall; // at 0x18, ball of this swing, to give it a spin
    f32 mSpin;         // at 0x1C, positive is topspin, negative is backspin
};

//! @}

#endif
