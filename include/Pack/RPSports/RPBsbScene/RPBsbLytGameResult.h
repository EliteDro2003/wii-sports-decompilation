#ifndef RP_SPORTS_BSB_LYT_GAME_RESULT_H
#define RP_SPORTS_BSB_LYT_GAME_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbJudge;
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Layout of the table with the runs of every inning
 */
class RPBsbLytGameResult : public RPUtlLyt {
public:
    RPBsbLytGameResult();
    virtual ~RPBsbLytGameResult(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28

    void Open(RPBsbJudge* pJudge);
    BOOL IsEnd() const;

private:
    void SetScores(RPBsbJudge* pJudge);
    void SetNumber(int team, int idx, int num, bool visible);
    void DrawIcons();
    void OpenButton();

public:
    f32 mTimer;                   // at 0x2C
    int mStep;                    // at 0x30
    RPSysKokeshiIcon* mpIcons[2]; // at 0x34, from RPBsbLytVsGame
};

//! @}

#endif
