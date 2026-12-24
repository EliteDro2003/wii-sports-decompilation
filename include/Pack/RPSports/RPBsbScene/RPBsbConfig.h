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
 * @details RPBsbMain creates it and fills in the game type and the teams.
 * RPBsbSequenceManager adds the field and the remotes. The sequences and the
 * controllers read it.
 *
 * The functions are in RPBsbSequenceBase.cpp.
 */
class RPBsbConfig {
public:
    /**
     * @brief Match or training game
     */
    enum EGameType {
        EGameType_Vs,       //!< Match
        EGameType_Homerun,  //!< Hitting Home Runs
        EGameType_Renzoku,  //!< Batting Practice
        EGameType_Uchiwake, //!< Swing Control
    };

    enum { cTeamNum = 2 };

    /**
     * @brief Settings of one team
     */
    struct Team {
        Team()
            : unk0(0), handSecondary(0), handPrimary(0), isCpu(false) {}

        int unk0;         // at 0x0, set to 0, never read
        u8 handSecondary; // at 0x4, hand to bat, 1 = left
        u8 handPrimary;   // at 0x5, hand to pitch, 1 = left
        bool isCpu;       // at 0x6
    };

public:
    RPBsbConfig();

    /**
     * @brief Sets the CPU skill from the skill level of the first player
     * @details Only for a match. A level of 1200 gives a skill of 1. A level
     * between 0 and 1200 first changes by a random number from -50 to 50.
     */
    void InitSkill();

public:
    RPBsbField* mpField;             // at 0x0
    RPBsbRemote* mpRemotes;          // at 0x4, one per team
    RPBsbCameraData* mpCameraData0;  // at 0x8, main view
    RPBsbCameraData* mpCameraData1;  // at 0xC, second view
    int mGameType;                   // at 0x10, EGameType
    int mCpuTeam;                    // at 0x14, 1, or 0 without a CPU team
    f32 mSkill;                      // at 0x18, of the CPU, from 0 to 1
    Team mTeams[cTeamNum];           // at 0x1C
};

//! @}

#endif
