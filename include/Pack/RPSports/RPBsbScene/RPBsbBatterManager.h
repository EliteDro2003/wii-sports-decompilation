#ifndef RP_SPORTS_BSB_BATTER_MANAGER_H
#define RP_SPORTS_BSB_BATTER_MANAGER_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatter;
class RPBsbField;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Keeps the batters of the team at bat and the batting order
 * @details RPBsbSequenceVs owns it, so only a game has one. When the teams
 * change sides, the sequence sets mTeam and gives it the nine batters of that
 * team. Both teams have their own place in the batting order.
 */
class RPBsbBatterManager {
public:
    enum { cTeamNum = 2, cBatterNum = 9 };

public:
    RPBsbBatterManager();
    virtual ~RPBsbBatterManager(); // at 0x8

    virtual void Calc(f32 step); // at 0xC
    virtual void CalcView();     // at 0x10

    void SetField(RPBsbField* pField);
    void SetBatter(int team, int no, RPBsbBatter* pBatter);
    void Reset();

    void Next();
    RPBsbBatter* GetCurrent() const;
    RPBsbBatter* GetFirst() const;

    void ResetPosition();
    void SetSide(int side);

public:
    int unk4;                           // at 0x4, set to 0, never read
    int mTeam;                          // at 0x8, team at bat
    f32 unkC;                           // at 0xC, set to 0, never read
    int mOrder[cTeamNum];               // at 0x10, current batter, -1 at first
    RPBsbBatter* mpBatters[cBatterNum]; // at 0x18, of the team at bat
    RPBsbField* mpField;                // at 0x3C
    int unk40;                          // at 0x40, never set or read
};

//! @}

#endif
