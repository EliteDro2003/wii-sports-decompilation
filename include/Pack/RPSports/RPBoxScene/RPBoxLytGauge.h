#ifndef RP_SPORTS_BOX_LYT_GAUGE_H
#define RP_SPORTS_BOX_LYT_GAUGE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
struct RPBoxLayoutArg;
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Clock, rounds and boxers during a match (boxGauge_00.brlyt)
 *
 * It lies at the bottom of the screen: a board with a lamp for each round and
 * the clock, and the name and face of a boxer on each side. RPBoxLayoutManager
 * owns it. RPBoxMain shows it whenever the fight starts or goes on, and hides it
 * for a knockdown and after the round.
 */
class RPBoxLytGauge : public RPSportsLytBase {
public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    void SetVisible(BOOL visible);
    void SetRound(int round);
    void SetNames(const RPBoxLayoutArg& rArg);
    void SetTime(int frame);

private:
    enum {
        cAnm_In,
        // Color of the lamp of each round
        cAnm_RoundOn0,
        cAnm_RoundOn1,
        cAnm_RoundOn2,
        cAnm_RoundOff0,
        cAnm_RoundOff1,
        cAnm_RoundOff2,
        // Digits of the clock
        cAnm_Minute,
        cAnm_Second10,
        cAnm_Second,
        cAnm_Player2P,  //!< The side of boxer 1 is red
        cAnm_PlayerCpu, //!< The side of boxer 1 is gray
        cAnm_Out,
        cAnmNum
    };

    enum {
        cPane_Gauge,
        cPane_Minute,
        cPane_Second10,
        cPane_Second,
        cPane_Round0,
        cPane_Round1,
        cPane_Round2,
        cPane_Player0, //!< Face of boxer 0
        cPane_Player1, //!< Face of boxer 1
        cPane_Frame,   //!< Side of boxer 1
        cPaneNum
    };

    enum { cTextBoxNum = 2, cRoundNum = 3, cDigitNum = 10 };

    void SetDigit(u16 anm, u16 pane, u16 digit);
    void ClearRounds();
    void DrawIcon(RPSysKokeshiIcon* pIcon, int pane);

private:
    RPSysKokeshiIcon* mpIcon0; // at 0x1C
    RPSysKokeshiIcon* mpIcon1; // at 0x20
    int mOutTimer;             // at 0x24, frames until the layout is gone
    u8 mRound;                 // at 0x28, or cRoundNum
    u16 mMinute;               // at 0x2A, digits, or cDigitNum before SetTime
    u16 mSecond10;             // at 0x2C
    u16 mSecond;               // at 0x2E
    f32 mFrameStep;            // at 0x30, from RPBoxLayoutManager, not used
};

//! @}

#endif
