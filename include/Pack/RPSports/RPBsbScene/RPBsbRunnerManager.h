#ifndef RP_SPORTS_BSB_RUNNER_MANAGER_H
#define RP_SPORTS_BSB_RUNNER_MANAGER_H
#include <Pack/types_pack.h>


//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbField;
class RPBsbFielder;
class RPBsbSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runners of the team at bat
 */
class RPBsbRunnerManager {
public:
    enum { cRunnerNum = 9 };

public:
    RPBsbRunnerManager();
    virtual ~RPBsbRunnerManager(); // at 0x8

    virtual void Calc(f32 step); // at 0xC
    virtual void CalcView();     // at 0x10

    void SetField(RPBsbField* pField);
    void SetRunner(int team, int no, RPBsbFielder* pRunner);
    void Reset();
    void ResetRunners();
    void ResetPosition();

public:
    int unk4;                            // at 0x4
    int mTeam;                           // at 0x8
    f32 unkC;                            // at 0xC
    bool unk10;                          // at 0x10
    RPBsbFielder* mpRunners[cRunnerNum]; // at 0x14
    RPBsbField* mpField;                 // at 0x38
    RPBsbSequenceVs* mpSequence;         // at 0x3C
};

//! @}

#endif
