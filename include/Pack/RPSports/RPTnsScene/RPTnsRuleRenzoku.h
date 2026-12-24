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
 *
 * @details RPTnsSequenceManager owns it. The trainer serves one ball after
 * another, and the player hits them back into the court. In the training, the
 * score is the number of returned balls until the first miss. The fitness test
 * has cBallNum balls. Every ball that the player hits adds to its score. The
 * misses and a short row of good balls lower the sum at the end.
 *
 * The player starts at the baseline and goes to the net after 10 balls, back
 * after 5 more, and so on.
 */
class RPTnsRuleRenzoku : public RPTnsRuleBase {
public:
    //! Balls in the fitness test
    enum { cBallNum = 50 };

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
    void FinishBall();
    void EndTest();

    /**
     * @brief Tests whether every ball of the fitness test is finished
     */
    bool IsLastBall() const {
        return mMissNum + mHitNum >= cBallNum;
    }

public:
    int mHitNum;    // at 0x38, balls that were returned
    int mMissNum;   // at 0x3C, lost balls, only counted in the fitness test
    int mServeNum;  // at 0x40, balls left to serve in the fitness test
    int mRemainNum; // at 0x44, balls left to hit, shown in the fitness test
    // These two are only counted in the fitness test
    int mCombo;      // at 0x48, balls returned in a row
    int mMaxCombo;   // at 0x4C
    f32 mScore;      // at 0x50, result of the fitness test, 0-1
    int mPlaceCount; // at 0x54, balls at this place (baseline or net)
};

//! @}

#endif
