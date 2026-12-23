#ifndef RP_SPORTS_BSB_LYT_GAME_RESULT_H
#define RP_SPORTS_BSB_LYT_GAME_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbJudge;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Layout of the table with the runs of every inning
 */
class RPBsbLytGameResult : public RPUtlLyt {
public:
    RPBsbLytGameResult();
    virtual ~RPBsbLytGameResult(); // at 0x8

    // TODO: The overrides are not known yet.

    void Open(RPBsbJudge* pJudge);
    BOOL IsEnd() const;

public:
    f32 unk2C; // at 0x2C
    int mStep; // at 0x30
    int unk34; // at 0x34, from RPBsbLytVsGame
    int unk38; // at 0x38, from RPBsbLytVsGame
};

//! @}

#endif
