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
 * @brief Decision of the judges after three rounds (boxJudge_00.brlyt)
 *
 * It has a row with two lamps for each round: blue on the left for boxer 0, red
 * on the right for boxer 1. After a draw both light up. Below are the points,
 * the number of rounds that a boxer won or drew.
 *
 * RPBoxLayoutManager owns it. RPBoxMain calls Start, then SetResult once the
 * state is cState_Open, and End two seconds after cState_Finish.
 */
class RPBoxLytJudge : public RPSportsLytBase {
public:
    /**
     * @brief States, see GetState
     */
    enum EState {
        cState_None,
        cState_In,      //!< Opening
        cState_Open,    //!< Waits for SetResult
        cState_Round0,  //!< Waits to light the lamps of the first round
        cState_Round1,  //!< Waits to light the lamps of the second round
        cState_Round2,  //!< Waits to light the lamps of the third round
        cState_Point,   //!< Waits to show the points
        cState_PointIn, //!< Plays the animation of the points
        cState_Finish,  //!< Everything is shown, lasts one frame
        cState_Out,     //!< Closing
    };

public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    void Start();
    void SetResult(RPBoxLayoutArg arg);
    void End();
    void SetLamp(int pane, int anm);
    void SetNumber(int pane, int number);

    int GetState() const {
        return mState;
    }

private:
    enum {
        cAnm_In,
        cAnm_Point0,
        cAnm_Point1,
        // Colors of the lamps: blue and red per round, and gray per lamp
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
        // Lamps of boxer 0, then of boxer 1, one per round
        cPane_Lamp00,
        cPane_Lamp01,
        cPane_Lamp02,
        cPane_Lamp10,
        cPane_Lamp11,
        cPane_Lamp12,
        cPaneNum
    };

    enum { cMessageNum = 5 };

    // Each number is drawn twice, the second one is the shadow
    enum {
        cText_Point0,
        cText_PointShadow0,
        cText_Point1,
        cText_PointShadow1,
        cTextBoxNum
    };

private:
    wchar_t mText[64];   // at 0x1C, work buffer for a number
    RPBoxLayoutArg mArg; // at 0x9C, from SetResult
    bool mIsActive;      // at 0xE4
    u16 mRound;          // at 0xE6, next round to show
    int mTimer;          // at 0xE8, frames until the next state
    int mPoint0;         // at 0xEC, of boxer 0 up to now
    int mPoint1;         // at 0xF0, of boxer 1 up to now
    int mState;          // at 0xF4, see EState
    bool mIsFirstWon;    // at 0xF8, whether boxer 0 got a point in round 0
};

//! @}

#endif
