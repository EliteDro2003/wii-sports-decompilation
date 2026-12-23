#ifndef RP_SPORTS_BOX_LYT_GAUGE_H
#define RP_SPORTS_BOX_LYT_GAUGE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
struct RPBoxLayoutArg;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Round timer and names of the boxers (guess)
 */
class RPBoxLytGauge : public RPSportsLytBase {
private:
    int unk1C;     // at 0x1C
    int unk20;     // at 0x20
    char unk24[0x28 - 0x24];
    s8 mRound;     // at 0x28
    u16 mMinute;   // at 0x2A
    u16 mSecond10; // at 0x2C
    u16 mSecond;   // at 0x2E
    char unk30[0x34 - 0x30];

public:
    virtual void Create();                         // at 0xC
    virtual void LoadResource(const char* pName);  // at 0x14
    virtual void Reset();                          // at 0x18
    virtual void Draw();                           // at 0x1C
    virtual void Calc();                           // at 0x20
    virtual void Exit();                           // at 0x24

    void SetTime(int frame);
    void SetNames(const RPBoxLayoutArg& rArg);
    void SetRound(int round);
    void SetVisible(BOOL visible);
};

//! @}

#endif
