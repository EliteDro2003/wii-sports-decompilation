#ifndef RP_SPORTS_BOX_LYT_JUDGE_H
#define RP_SPORTS_BOX_LYT_JUDGE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxLayoutArg.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Referee calls, count and match result (guess)
 */
class RPBoxLytJudge : public RPSportsLytBase {
public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    /**
     * @brief Opens the layout with all lamps off
     */
    void Start();
    /**
     * @brief Shows who won each round, one after the other
     */
    void SetResult(RPBoxLayoutArg arg);
    /**
     * @brief Closes the layout
     */
    void End();
    /**
     * @brief Stops the animation of a lamp
     */
    void StopLamp(int pane, int anm);
    /**
     * @brief Shows the points of a boxer
     */
    void SetNumber(int pane, int number);

    int GetState() const {
        return mState;
    }

private:
    enum {
        cAnm_In,
        cAnm_Point0,
        cAnm_Point1,
        cAnm_LampB0,
        cAnm_LampB1,
        cAnm_LampB2,
        cAnm_LampR0,
        cAnm_LampR1,
        cAnm_LampR2,
        cAnm_LampOff0,
        cAnm_LampOff1,
        cAnm_LampOff2,
        cAnm_LampOff3,
        cAnm_LampOff4,
        cAnm_LampOff5,
        cAnm_Out,
        cAnmNum
    };

    enum {
        cPane_Judge,
        cPane_Point0,
        cPane_Point1,
        cPane_Lamp00,
        cPane_Lamp01,
        cPane_Lamp02,
        cPane_Lamp10,
        cPane_Lamp11,
        cPane_Lamp12,
        cPaneNum
    };

    enum { cMessageNum = 5, cTextBoxNum = 4 };

    enum EState {
        cState_None,
        cState_In,
        cState_Open,
        cState_Round0,
        cState_Round1,
        cState_Round2,
        cState_Point,
        cState_PointIn,
        cState_Finish,
        cState_Out,
    };

private:
    wchar_t mText[64];   // at 0x1C
    RPBoxLayoutArg mArg; // at 0x9C
    bool mIsActive;      // at 0xE4
    u16 mRound;          // at 0xE6
    int mTimer;          // at 0xE8, frames until the next state
    int mPoint0;         // at 0xEC
    int mPoint1;         // at 0xF0
    int mState;          // at 0xF4
    bool mIsFirstWon;    // at 0xF8, whether boxer 0 got a point in round 0
};

//! @}

#endif
