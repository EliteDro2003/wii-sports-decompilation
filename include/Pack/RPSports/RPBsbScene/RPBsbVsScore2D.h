#ifndef RP_SPORTS_BSB_VS_SCORE_2D_H
#define RP_SPORTS_BSB_VS_SCORE_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytVsGame;
class RPBsbScore;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the score during a match
 */
class RPBsbVsScore2D : public RPUtlObject {
public:
    RPBsbVsScore2D(RPBsbScore* pScore);
    virtual ~RPBsbVsScore2D(); // at 0x8

    // TODO: The overrides are not known yet.

    void Show();
    void Hide();
    /**
     * @brief Shows the name of the current inning
     */
    void UpdateInning();
    void SetLyt(RPBsbLytVsGame* pLyt);
    void StartScore(int team, int score);

private:
    int unk14;             // at 0x14
    int unk18;             // at 0x18
    int unk1C;             // at 0x1C
    int unk20;             // at 0x20
    f32 unk24;             // at 0x24
    RPBsbScore* mpScore;   // at 0x28
    RPBsbLytVsGame* mpLyt; // at 0x2C
    void* unk30;           // at 0x30
    void* unk34;           // at 0x34
    void* unk38;           // at 0x38
};

//! @}

#endif
