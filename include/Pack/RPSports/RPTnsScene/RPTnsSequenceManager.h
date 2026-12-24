#ifndef RP_SPORTS_TNS_SEQUENCE_MANAGER_H
#define RP_SPORTS_TNS_SEQUENCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsPhaseBase;
class RPTnsRuleBase;
class RPTnsRuleKabeuchi;
class RPTnsRuleMatch;
class RPTnsRuleNeraiuchi;
class RPTnsRuleRenzoku;
class RPTnsSequenceKabeuchi;
class RPTnsSequenceNeraiuchi;
class RPTnsSequenceRenzoku;
class RPTnsSequenceSelect;
class RPTnsSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runs the phases and the rule of a game
 *
 * @details RPTnsMain has one. A phase is one step of a game, for example the
 * position select or a rally. Only one is active, and it picks the next one
 * with SetNextPhase. The sequence classes (RPTnsSequenceSelect and so on) own
 * the phases, and mpPhases lists them by the EPhase of these classes.
 *
 * The rule of the game mode counts the points. The phases read it.
 *
 * The counters belong to the active phase and remember what it already did. A
 * counter is created by the first call with its key. A phase change deletes all
 * of them. See RPTnsSequenceCommon.h for the helpers that use them.
 */
class RPTnsSequenceManager : public RP_DEBUG_STUB_2 {
public:
    enum { cPhaseNum = 29, cCounterNum = 30, cRuleNum = 5 };

    struct Counter {
        int key;   // at 0x0
        int value; // at 0x4
    };

public:
    RPTnsSequenceManager();
    virtual ~RPTnsSequenceManager() {} // at 0x8

    void Reset();
    void Calc();
    void CalcRule();

    void SetNextPhase(int phase);

    BOOL Wait(int key, int value);
    BOOL IsFirst(int key);
    BOOL IsCounterOn(int key);
    void SetCounter(int key, int value);

    BOOL IsTrigger(u32 buttons, int* pPlayer);
    BOOL IsSkip();
    BOOL IsVersus();

    RPTnsRuleMatch* GetRuleMatch() const {
        return mpRuleMatch;
    }
    RPTnsRuleRenzoku* GetRuleRenzoku() const {
        return mpRuleRenzoku;
    }
    RPTnsRuleNeraiuchi* GetRuleNeraiuchi() const {
        return mpRuleNeraiuchi;
    }
    RPTnsRuleKabeuchi* GetRuleKabeuchi() const {
        return mpRuleKabeuchi;
    }

    RPTnsRuleBase* GetRule() const {
        return mpRule;
    }
    int GetPhase() const {
        return mPhase;
    }

public:
    RPTnsPhaseBase* mpPhases[cPhaseNum]; // at 0x4
    RPTnsPhaseBase* mpPhase;             // at 0x78
    int mPhase;                          // at 0x7C, index in mpPhases
    int mNextPhase;                      // at 0x80, -1 for no change
    Counter mCounters[cCounterNum];      // at 0x84
    Counter* mpCounterEnd;               // at 0x174, first unused counter
    RPTnsRuleMatch* mpRuleMatch;         // at 0x178
    // Never set. By its place, maybe a rule for the unused index 1 of ERule
    void* unk17C;                        // at 0x17C
    RPTnsRuleRenzoku* mpRuleRenzoku;     // at 0x180
    RPTnsRuleNeraiuchi* mpRuleNeraiuchi; // at 0x184
    RPTnsRuleKabeuchi* mpRuleKabeuchi;   // at 0x188
    // Indexed by RPTnsConfig::ERule. Index 1 is never set
    RPTnsRuleBase* mpRules[cRuleNum];    // at 0x18C
    RPTnsRuleBase* mpRule;               // at 0x1A0, rule of the game mode
    RPTnsSequenceSelect* mpSequenceSelect;         // at 0x1A4
    RPTnsSequenceVs* mpSequenceVs;                 // at 0x1A8
    RPTnsSequenceRenzoku* mpSequenceRenzoku;       // at 0x1AC
    RPTnsSequenceNeraiuchi* mpSequenceNeraiuchi;   // at 0x1B0
    RPTnsSequenceKabeuchi* mpSequenceKabeuchi;     // at 0x1B4
};

//! @}

#endif
