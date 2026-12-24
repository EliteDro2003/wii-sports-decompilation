#ifndef RP_SPORTS_BSB_RUNNER_MANAGER_H
#define RP_SPORTS_BSB_RUNNER_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbField;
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
    /**
     * @brief Puts all runners at the batter's box
     */
    void ResetPosition();
    /**
     * @brief Sends the batter and the runners to the next bases
     *
     * @param batter Number of the batter
     * @param num Number of bases to run
     * @param forced Whether only the runners in front of the batter run
     */
    void StartRun(int batter, int num, BOOL forced);
    /**
     * @brief Tests whether a marked runner is still running
     */
    bool IsMarkedRunning();

private:
    enum EStep {
        cStep_Wait, // Nobody is running
        cStep_Run,
        cStep_End, // Short delay after the last runner stops
    };

    RPBsbFielder* FindRunner(int batter) {
        RPBsbFielder* pRunner;

        for (int i = 0; i < cRunnerNum; i++) {
            pRunner = mpRunners[i];

            if (batter == pRunner->mPlayerNo) {
                break;
            }
        }

        return pRunner;
    }

public:
    int mStep;                           // at 0x4
    int mTeam;                           // at 0x8
    f32 mTimer;                          // at 0xC
    bool mIsRunning;                     // at 0x10
    RPBsbFielder* mpRunners[cRunnerNum]; // at 0x14
    RPBsbField* mpField;                 // at 0x38
    RPBsbSequenceVs* mpSequence;         // at 0x3C
};

//! @}

#endif
