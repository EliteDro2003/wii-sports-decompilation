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
 */
class RPTnsRuleNeraiuchi : public RPTnsRuleBase {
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

    /**
     * @brief Starts the timer
     */
    void StartTimer();

private:
    /**
     * @brief Ends the fitness test and calculates its result
     */
    void EndTest();
    bool IsLastBall() const {
        return mMissNum + mHitNum >= 30;
    }

public:
    int mHitNum;    // at 0x38, balls that went between the poles
    int mMissNum;   // at 0x3C
    int mServeNum;  // at 0x40, balls left to serve in the fitness test
    int mRemainNum; // at 0x44, balls left to finish
    f32 mScore;     // at 0x48, result of the fitness test
    int mTimer;     // at 0x4C, frames until a sound starts
};

//! @}

#endif
