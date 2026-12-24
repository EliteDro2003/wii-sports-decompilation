#ifndef RP_SPORTS_TNS_RULE_NERAIUCHI_H
#define RP_SPORTS_TNS_RULE_NERAIUCHI_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Rule of the aim training ("Timing Your Swing")
 *
 * @details RPTnsSequenceManager owns it. The trainer serves one ball after
 * another, and the player hits them through the moving goal of RPTnsPole. In
 * the training, the score is the number of balls that went through the goal
 * until the first miss. The fitness test has cBallNum balls. Every ball that
 * the player hits adds to its score, and the misses lower the sum at the end.
 */
class RPTnsRuleNeraiuchi : public RPTnsRuleBase {
public:
    //! Balls in the fitness test
    enum { cBallNum = 30 };

public:
    RPTnsRuleNeraiuchi();
    virtual ~RPTnsRuleNeraiuchi(); // at 0x8

    virtual void OnReset() override;      // at 0xC
    virtual void Calc() override;         // at 0x10
    virtual void OnStartPoint() override; // at 0x14
    virtual void OnShot(RPTnsPlayer* pPlayer,
                        BOOL isAfter) override; // at 0x18
    virtual void OnBallEvent(RPTnsBall* pBall,
                             int event) override; // at 0x1C

    void StartTimer();

private:
    void EndTest();

    /**
     * @brief Tests whether every ball of the fitness test is finished
     */
    bool IsLastBall() {
        return mMissNum + mHitNum >= cBallNum;
    }

public:
    int mHitNum;    // at 0x38, balls that went between the poles
    int mMissNum;   // at 0x3C, lost balls, only counted in the fitness test
    int mServeNum;  // at 0x40, balls left to serve in the fitness test
    int mRemainNum; // at 0x44, balls left to hit, shown in the fitness test
    f32 mScore;     // at 0x48, result of the fitness test, 0-1
    int mTimer;     // at 0x4C, frames until SE_POLE_MISS starts, see StartTimer
};

//! @}

#endif
