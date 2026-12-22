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
    /**
     * @brief Updates the rule
     */
    void CalcRule();

    /**
     * @brief Sets the phase for the next frame
     */
    void SetNextPhase(int phase);

    // The counters are created by the first call with their key

    /**
     * @brief Counts down once per call from a value
     *
     * @return Whether the counter still runs
     */
    BOOL Wait(int key, int value);
    /**
     * @brief Tests whether this is the first call with a key
     */
    BOOL IsFirst(int key);
    /**
     * @brief Tests whether a counter is above zero (it starts at one)
     */
    BOOL IsCounterOn(int key);
    void SetCounter(int key, int value);

    /**
     * @brief Tests whether a player pressed one of the buttons
     *
     * @param buttons Button mask
     * @param[out] pPlayer Player that pressed it (may be NULL)
     */
    BOOL IsTrigger(u32 buttons, int* pPlayer);
    /**
     * @brief Tests whether a player pressed a button to skip a demo, and plays
     * the sound
     */
    BOOL IsSkip();
    /**
     * @brief Tests whether both teams have a player that isn't a CPU
     */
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
    int mPhase;                          // at 0x7C
    int mNextPhase;                      // at 0x80
    Counter mCounters[cCounterNum];      // at 0x84
    Counter* mpCounterEnd;               // at 0x174
    RPTnsRuleMatch* mpRuleMatch;         // at 0x178
    void* unk17C;                        // at 0x17C, never set
    RPTnsRuleRenzoku* mpRuleRenzoku;     // at 0x180
    RPTnsRuleNeraiuchi* mpRuleNeraiuchi; // at 0x184
    RPTnsRuleKabeuchi* mpRuleKabeuchi;   // at 0x188
    RPTnsRuleBase* mpRules[cRuleNum];    // at 0x18C
    RPTnsRuleBase* mpRule;               // at 0x1A0
    RPTnsSequenceSelect* mpSequenceSelect;         // at 0x1A4
    RPTnsSequenceVs* mpSequenceVs;                 // at 0x1A8
    RPTnsSequenceRenzoku* mpSequenceRenzoku;       // at 0x1AC
    RPTnsSequenceNeraiuchi* mpSequenceNeraiuchi;   // at 0x1B0
    RPTnsSequenceKabeuchi* mpSequenceKabeuchi;     // at 0x1B4
};

//! @}

#endif
