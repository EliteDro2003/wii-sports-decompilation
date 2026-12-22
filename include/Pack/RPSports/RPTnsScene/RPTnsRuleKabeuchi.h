#ifndef RP_SPORTS_TNS_RULE_KABEUCHI_H
#define RP_SPORTS_TNS_RULE_KABEUCHI_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Rule of the wall training ("Target Practice")
 */
class RPTnsRuleKabeuchi : public RPTnsRuleBase {
public:
    RPTnsRuleKabeuchi();
    virtual ~RPTnsRuleKabeuchi(); // at 0x8

    virtual void OnReset() override;      // at 0xC
    virtual void Calc() override;         // at 0x10
    virtual void OnStartPoint() override; // at 0x14
    virtual void OnShot(RPTnsPlayer* pPlayer,
                        BOOL isAfter) override; // at 0x18
    virtual void OnBallEvent(RPTnsBall* pBall,
                             int event) override; // at 0x1C

public:
    int mHitNum;    // at 0x38, targets that were hit
    int mRemainNum; // at 0x3C, targets left in the fitness test
    int mShotNum;   // at 0x40, shots since the last target
    int mMissNum;   // at 0x44
    f32 mScore;     // at 0x48, result of the fitness test
};

//! @}

#endif
