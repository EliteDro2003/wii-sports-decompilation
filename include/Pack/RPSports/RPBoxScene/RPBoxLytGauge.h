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
 * @brief Round timer and names of the boxers (guess)
 */
class RPBoxLytGauge : public RPSportsLytBase {
public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    /**
     * @brief Shows or hides the layout with an animation
     */
    void SetVisible(BOOL visible);
    /**
     * @brief Lights the lamp of a round
     *
     * @param round Round, or 3 for none
     */
    void SetRound(int round);
    /**
     * @brief Sets the names and faces of the boxers
     */
    void SetNames(const RPBoxLayoutArg& rArg);
    /**
     * @brief Sets the clock
     *
     * @param frame Remaining time in frames
     */
    void SetTime(int frame);

private:
    enum {
        cAnm_In,
        cAnm_RoundOn0,
        cAnm_RoundOn1,
        cAnm_RoundOn2,
        cAnm_RoundOff0,
        cAnm_RoundOff1,
        cAnm_RoundOff2,
        cAnm_Minute,
        cAnm_Second10,
        cAnm_Second,
        cAnm_Player2P,
        cAnm_PlayerCpu,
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
        cPane_Player0,
        cPane_Player1,
        cPane_Frame,
        cPaneNum
    };

    enum { cTextBoxNum = 2, cRoundNum = 3, cDigitNum = 10 };

    /**
     * @brief Shows a digit of the clock
     */
    void SetDigit(u16 anm, u16 pane, u16 digit);
    /**
     * @brief Turns the lamps of all rounds off
     */
    void ClearRounds();
    void DrawIcon(RPSysKokeshiIcon* pIcon, int pane);

private:
    RPSysKokeshiIcon* mpIcon0; // at 0x1C
    RPSysKokeshiIcon* mpIcon1; // at 0x20
    int mOutTimer;             // at 0x24, frames until the layout is gone
    u8 mRound;                 // at 0x28
    u16 mMinute;               // at 0x2A
    u16 mSecond10;             // at 0x2C
    u16 mSecond;               // at 0x2E
    f32 unk30;                 // at 0x30, copied from RPBoxLayoutManager
};

//! @}

#endif
