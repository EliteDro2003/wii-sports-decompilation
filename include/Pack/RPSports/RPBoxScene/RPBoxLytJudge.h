#ifndef RP_SPORTS_BOX_LYT_JUDGE_H
#define RP_SPORTS_BOX_LYT_JUDGE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxLayoutArg.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Referee calls, count and match result (guess)
 */
class RPBoxLytJudge : public RPSportsLytBase {
private:
    wchar_t mNumber[64]; // at 0x1C
    RPBoxLayoutArg mArg; // at 0x9C
    bool mIsActive;      // at 0xE4
    int mWait;           // at 0xE8
    int unkEC;           // at 0xEC
    int unkF0;           // at 0xF0
    int mState;          // at 0xF4
    char unkF8[0xFC - 0xF8];

public:
    virtual void Create();                         // at 0xC
    virtual void LoadResource(const char* pName);  // at 0x14
    virtual void Reset();                          // at 0x18
    virtual void Draw();                           // at 0x1C
    virtual void Calc();                           // at 0x20
    virtual void Exit();                           // at 0x24

    void Start();
    void SetResult(RPBoxLayoutArg arg);
    void End();
    void Play(int pane, int anm);
    void SetNumber(int pane, int number);

    int GetState() const {
        return mState;
    }
};

//! @}

#endif
