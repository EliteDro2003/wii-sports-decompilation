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
 * @details RPBsbSequenceVs owns it, the training has none. The runners are the
 * RPBsbFielder objects of the team at bat. They wait at the bench until it is
 * their turn to run. Each change of sides gives the manager the other team.
 *
 * After a hit or a walk StartRun sends the runners off. When the last one has
 * stopped, the manager waits a moment and ends the play. mIsRunning is set
 * during this time.
 */
class RPBsbRunnerManager {
public:
    //! Players of a team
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
    void StartRun(int batter, int num, BOOL forced);
    bool IsRunScored();

private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        cStep_Wait, // Nobody is running
        cStep_Run,
        cStep_End, // Short delay after the last runner stops
    };

    /**
     * @brief Finds the runner who is the same player as a batter
     *
     * @param batter RPBsbAvatar::mPlayerNo, it must be in the team
     */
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
    int mStep;                           // at 0x4, EStep
    int mTeam;                           // at 0x8, only for the bench
    f32 mTimer;                          // at 0xC, frames, for cStep_End
    bool mIsRunning;                     // at 0x10, StartRun until EndPlay
    RPBsbFielder* mpRunners[cRunnerNum]; // at 0x14, in the batting order
    RPBsbField* mpField;                 // at 0x38
    RPBsbSequenceVs* mpSequence;         // at 0x3C
};

//! @}

#endif
