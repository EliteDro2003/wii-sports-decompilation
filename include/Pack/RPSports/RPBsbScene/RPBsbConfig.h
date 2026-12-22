#ifndef RP_SPORTS_BSB_CONFIG_H
#define RP_SPORTS_BSB_CONFIG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbCameraData;
class RPBsbField;
class RPBsbRemote;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Settings of the current game
 * @details The functions are in RPBsbSequenceBase.cpp.
 */
class RPBsbConfig {
public:
    enum EGameType {
        EGameType_Vs,
        EGameType_Homerun,
        EGameType_Renzoku,
        EGameType_Uchiwake,
    };

    enum { cTeamNum = 2 };

    /**
     * @brief Settings of one team
     */
    struct Team {
        Team()
            : unk0(0), handSecondary(0), handPrimary(0), isCpu(false) {}

        int unk0;         // at 0x0
        u8 handSecondary; // at 0x4
        u8 handPrimary;   // at 0x5
        bool isCpu;       // at 0x6
    };

public:
    RPBsbConfig();

    /**
     * @brief Sets the CPU skill from the skill level of the first player
     */
    void InitSkill();

public:
    RPBsbField* mpField;             // at 0x0
    RPBsbRemote* mpRemotes;          // at 0x4, one per team
    RPBsbCameraData* mpCameraData0;  // at 0x8
    RPBsbCameraData* mpCameraData1;  // at 0xC
    int mGameType;                   // at 0x10
    int mCpuTeam;                    // at 0x14, or 0 without a CPU team
    f32 mSkill;                      // at 0x18, from 0 to 1
    Team mTeams[cTeamNum];           // at 0x1C
};

//! @}

#endif
