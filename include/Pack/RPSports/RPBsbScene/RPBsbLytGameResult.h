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
 * @brief Table with the runs of every inning at the end of a match
 * @details RPBsbSequenceVs owns it, opens it after the match and waits for
 * IsEnd. RPSportsWipeText3D draws the 3D score that belongs to it. Both stay
 * until the player presses the A Button.
 */
class RPBsbLytGameResult : public RPUtlLyt {
public:
    /**
     * @brief Steps of the display (mStep)
     */
    enum EStep {
        EStep_OpenButton,
        EStep_WaitButton,
        EStep_Close,
        EStep_End
    };

public:
    RPBsbLytGameResult();
    virtual ~RPBsbLytGameResult(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void Open(RPBsbJudge* pJudge);
    BOOL IsEnd() const;

private:
    void SetScores(RPBsbJudge* pJudge);
    void SetNumber(int team, int idx, int num, bool visible);
    void DrawIcons();
    void OpenButton();

public:
    f32 mTimer;                   // at 0x2C, in frames
    int mStep;                    // at 0x30, EStep
    RPSysKokeshiIcon* mpIcons[2]; // at 0x34, from RPBsbLytVsGame
};

//! @}

#endif
