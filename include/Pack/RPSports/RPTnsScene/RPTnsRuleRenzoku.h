#ifndef RP_SPORTS_TNS_RULE_RENZOKU_H
#define RP_SPORTS_TNS_RULE_RENZOKU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Rule of the return training ("Returning Balls")
 */
class RPTnsRuleRenzoku : public RPTnsRuleBase {
public:
    RPTnsRuleRenzoku();
    virtual ~RPTnsRuleRenzoku(); // at 0x8

    virtual void OnReset() override;      // at 0xC
    virtual void Calc() override;         // at 0x10
    virtual void OnStartPoint() override; // at 0x14
    virtual void OnShot(RPTnsPlayer* pPlayer,
                        BOOL isAfter) override; // at 0x18
    virtual void OnBallEvent(RPTnsBall* pBall,
                             int event) override; // at 0x1C

private:
    /**
     * @brief Counts a finished ball, and moves the player to the other side of
     * the court now and then
     */
    void FinishBall();
    /**
     * @brief Ends the fitness test and calculates its result
     */
    void EndTest();
    bool IsLastBall() const {
        return mMissNum + mHitNum >= 50;
    }

public:
    int mHitNum;     // at 0x38, balls that were returned
    int mMissNum;    // at 0x3C
    int mServeNum;   // at 0x40, balls left to serve in the fitness test
    int mRemainNum;  // at 0x44, balls left to finish
    int mCombo;      // at 0x48, balls returned in a row
    int mMaxCombo;   // at 0x4C
    f32 mScore;      // at 0x50, result of the fitness test
    int mSideCount;  // at 0x54, balls since the player changed sides
};

//! @}

#endif
