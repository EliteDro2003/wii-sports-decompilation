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
 * @brief Layout of the score and the counts in a match (bblVsGame_00)
 * @details RPBsbSequenceVs owns it. RPBsbVsScore2D sets the score, the inning
 * and the counts, and RPBsbRunner2D sets the runners. The score with the Mii
 * icons is at the upper right. The lamps for balls, strikes and outs and the
 * bases are at the upper left.
 */
class RPBsbLytVsGame : public RPUtlLyt {
public:
    enum { cTeamNum = 2 };

public:
    RPBsbLytVsGame();
    virtual ~RPBsbLytVsGame(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28
    virtual void VF_0x2C();        // at 0x2C, the purpose is unknown

    void SetBallNum(int num);
    void SetStrikeNum(int num);
    void SetOutNum(int num);

    void StartIn();
    void StartOut();

    void PlayScore(int team);
    bool IsScoreFinished(int team);
    void SetScore(int team, int score);
    void SetInning(int inning);

    void SetTeam(int team);
    void SetCpuIndex(int team, int cpu);
    void SetIsCpu(int team, BOOL isCpu);
    void SetRunnerOn(int base);
    void SetRunnerOff(int base);

private:
    void CreateIcons();
    void DrawIcons();

public:
    f32 unk2C;               // at 0x2C, set to 0 and never read
    bool mIsRunnerOn[3];     // at 0x30, from first to third base
    int mStrikeNum;          // at 0x34
    int mBallNum;            // at 0x38
    int mOutNum;             // at 0x3C
    int mCpuIndex[cTeamNum]; // at 0x40, Mii of a CPU team in the CPU database
    BOOL mIsCpu[cTeamNum];   // at 0x48
    RPSysKokeshiIcon* mpIcons[cTeamNum]; // at 0x50
};

//! @}

#endif
