#ifndef RP_SPORTS_BOX_LYT_EXPLAIN_H
#define RP_SPORTS_BOX_LYT_EXPLAIN_H
#include <Pack/types_pack.h>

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
 * @brief Explanation of the controls (guess)
 */
class RPBoxLytExplain : public RPUtlLytObject {
private:
    RPSysLayout* mpLayout;        // at 0x4
    RPSysLytAnmObj** mppAnmObjs;  // at 0x8
    nw4r::lyt::Pane** mppPanes;   // at 0xC
    RPSysLytTextBox** mppTexts;   // at 0x10
    char unk14[0x1C - 0x14];
    int mNextKind;  // at 0x1C
    int unk20;      // at 0x20
    bool mIsActive; // at 0x24
    bool mIsNext;   // at 0x25
    f32 mFrame;     // at 0x28

public:
    virtual void Configure();                      // at 0xC
    virtual void LoadResource(const char* pName);  // at 0x14
    virtual void Reset();                          // at 0x18
    virtual void UserDraw();                       // at 0x1C
    virtual void Calc();                           // at 0x20
    virtual void Exit();                           // at 0x24

    void Close(int kind, BOOL isWait);
    void Open(int kind, BOOL isWait, int unk8, int unk44);

    bool IsActive() const {
        return mIsActive;
    }
};

//! @}

#endif
