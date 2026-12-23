#ifndef RP_SPORTS_BOX_LYT_F_TEST_H
#define RP_SPORTS_BOX_LYT_F_TEST_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytObject.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPSysKokeshiIcon;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Score of the fitness test and trainings (guess)
 */
class RPBoxLytFTest : public RPUtlLytObject {
private:
    RPSysLayout* mpLayout;        // at 0x4
    RPSysLytAnmObj** mppAnmObjs;  // at 0x8
    nw4r::lyt::Pane** mppPanes;   // at 0xC
    RPSysLytTextBox** mppTexts;   // at 0x10
    bool mIsOpen;            // at 0x14
    int unk18;               // at 0x18
    f32 unk1C;               // at 0x1C
    bool unk20;              // at 0x20
    RPSysKokeshiIcon* mpIcon; // at 0x24
    int mKind;               // at 0x28
    char unk2C[0xAC - 0x2C];
    int unkAC;               // at 0xAC
    char unkB0[0xB8 - 0xB0];

public:
    virtual void Configure();                      // at 0xC
    virtual void LoadResource(const char* pName);  // at 0x14
    virtual void Reset();                          // at 0x18
    virtual void UserDraw();                       // at 0x1C
    virtual void Calc();                           // at 0x20
    virtual void Exit();                           // at 0x24

    void SetScale(f32 scale);
    void SetScore(int score, BOOL isAdd);
    void Close(int kind);
    void Open(int kind);
};

//! @}

#endif
