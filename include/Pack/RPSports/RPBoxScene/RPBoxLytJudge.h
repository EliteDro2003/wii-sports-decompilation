#ifndef RP_SPORTS_BOX_LYT_JUDGE_H
#define RP_SPORTS_BOX_LYT_JUDGE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxLayoutArg.h>
#include <Pack/RPUtility/RPUtlLytObject.h>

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
class RPBoxLytJudge : public RPUtlLytObject {
private:
    RPSysLayout* mpLayout;        // at 0x4
    RPSysLytAnmObj** mppAnmObjs;  // at 0x8
    nw4r::lyt::Pane** mppPanes;   // at 0xC
    RPSysLytTextBox** mppTexts;   // at 0x10
    char unk14[0x18 - 0x14];
    int unk18;           // at 0x18
    wchar_t mNumber[64]; // at 0x1C
    RPBoxLayoutArg mArg; // at 0x9C
    bool mIsActive;      // at 0xE4
    int mWait;           // at 0xE8
    int unkEC;           // at 0xEC
    int unkF0;           // at 0xF0
    int mState;          // at 0xF4
    char unkF8[0xFC - 0xF8];

public:
    virtual void Configure();                      // at 0xC
    virtual void LoadResource(const char* pName);  // at 0x14
    virtual void Reset();                          // at 0x18
    virtual void UserDraw();                       // at 0x1C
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
