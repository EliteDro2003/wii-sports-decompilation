#ifndef RP_SPORTS_BSB_LYT_VS_GAME_H
#define RP_SPORTS_BSB_LYT_VS_GAME_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Layout of the score and the counts in a match
 */
class RPBsbLytVsGame : public RPUtlLyt {
public:
    enum { cTeamNum = 2 };

public:
    RPBsbLytVsGame();
    virtual ~RPBsbLytVsGame(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28
    virtual void VF_0x2C(); // at 0x2C


    void SetBallNum(int num);
    void SetStrikeNum(int num);
    void SetOutNum(int num);

    void StartIn();
    void StartOut();

    /**
     * @brief Starts the animation of a score that changes
     */
    void PlayScore(int team);
    bool IsScoreFinished(int team);
    void SetScore(int team, int score);
    /**
     * @brief Shows which inning is played (1 to 3)
     */
    void SetInning(int inning);

    /**
     * @brief Marks the team at bat
     */
    void SetTeam(int team);
    void SetCpuIndex(int team, int cpu);
    void SetIsCpu(int team, BOOL isCpu);
    /**
     * @brief Shows a runner on a base
     *
     * @param base 0 = first base
     */
    void SetRunnerOn(int base);
    void SetRunnerOff(int base);

private:
    void CreateIcons();
    void DrawIcons();

public:
    f32 unk2C;               // at 0x2C
    bool mIsRunnerOn[3];     // at 0x30
    int mStrikeNum;          // at 0x34
    int mBallNum;            // at 0x38
    int mOutNum;             // at 0x3C
    int mCpuIndex[cTeamNum]; // at 0x40
    BOOL mIsCpu[cTeamNum];   // at 0x48
    RPSysKokeshiIcon* mpIcons[cTeamNum]; // at 0x50
};

//! @}

#endif
