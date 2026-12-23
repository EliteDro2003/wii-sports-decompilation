#ifndef RP_SPORTS_BSB_LYT_VS_GAME_H
#define RP_SPORTS_BSB_LYT_VS_GAME_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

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

    // TODO: The overrides are not known yet.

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

public:
    f32 unk2C;               // at 0x2C
    int unk30;               // at 0x30
    int unk34;               // at 0x34
    int unk38;               // at 0x38
    int unk3C;               // at 0x3C
    int mCpuIndex[cTeamNum]; // at 0x40
    BOOL mIsCpu[cTeamNum];   // at 0x48
    int unk50;               // at 0x50
    int unk54;               // at 0x54
};

//! @}

#endif
