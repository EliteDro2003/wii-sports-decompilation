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

    /**
     * @brief Moves on to the next batter of the team at bat
     */
    void Next();
    RPBsbBatter* GetCurrent() const;
    RPBsbBatter* GetFirst() const;

    /**
     * @brief Puts all batters at the batter's box
     */
    void ResetPosition();
    void SetSide(int side);

public:
    int unk4;                          // at 0x4
    int mTeam;                         // at 0x8
    f32 unkC;                          // at 0xC
    int mOrder[cTeamNum];              // at 0x10
    RPBsbBatter* mpBatters[cBatterNum]; // at 0x18
    RPBsbField* mpField;               // at 0x3C
    int unk40;                         // at 0x40
};

//! @}

#endif
