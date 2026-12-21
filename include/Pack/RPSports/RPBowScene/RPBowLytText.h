#ifndef RP_SPORTS_BOW_LYT_TEXT_H
#define RP_SPORTS_BOW_LYT_TEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

struct SceneContext;

//! @addtogroup rp_bow
//! @{

class RPBowGuidanceLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    s32 mAnimationState;          // offset 0x10, size 0x4
    RPSysLytAnmObj* mpAnm1;       // offset 0x14, size 0x4
    RPSysLytAnmObj* mpAnm2;       // offset 0x18, size 0x4
    RPSysMessage* mpMessage;      // offset 0x1C, size 0x4
    RPSysLytTextBox* mpTextBox1;  // offset 0x20, size 0x4
    nw4r::lyt::Pane* mpPane1;     // offset 0x24, size 0x4
    u8 mFlag28;                   // offset 0x28, size 0x1
    u8 pad_29[0x3];               // offset 0x29, size 0x3
};

class RPBowEventTextLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;               // offset 0xC, size 0x4
    RPSysLytTextBox* mpTextBoxes[2][2];  // offset 0x10, size 0x10
    RPSysMessage* mpMessage;             // offset 0x20, size 0x4
    RPSysLytAnmObj* mpAnm1;              // offset 0x24, size 0x4
    RPSysLytAnmObj* mpAnm2;              // offset 0x28, size 0x4
    s32 mAnimationState;                 // offset 0x2C, size 0x4
    nw4r::lyt::Pane* mpPane1;            // offset 0x30, size 0x4
    nw4r::lyt::Pane* mpPane2;            // offset 0x34, size 0x4
    RPSysLytTextBox* mpTextBox5;         // offset 0x38, size 0x4
    RPSysLytTextBox* mpTextBox6;         // offset 0x3C, size 0x4
    RPSysLytAnmObj* mpAnm3;              // offset 0x40, size 0x4
    nw4r::lyt::Pane* mpPane3;            // offset 0x44, size 0x4
    s32 mField48;                        // offset 0x48, size 0x4
};

class RPBowTrainingStageLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    s32 mAnimationState;          // offset 0x10, size 0x4
    RPSysLytTextBox* mpTextBox1;  // offset 0x14, size 0x4
    RPSysLytTextBox* mpTextBox2;  // offset 0x18, size 0x4
    RPSysMessage* mpMessage;      // offset 0x1C, size 0x4
};

class RPBowPowerThrowsStageLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    s32 mAnimationState;          // offset 0x10, size 0x4
    RPSysLytTextBox* mpTextBox1;  // offset 0x14, size 0x4
    RPSysLytTextBox* mpTextBox2;  // offset 0x18, size 0x4
    RPSysLytTextBox* mpTextBox3;  // offset 0x1C, size 0x4
    RPSysLytTextBox* mpTextBox4;  // offset 0x20, size 0x4
    RPSysMessage* mpMessage;      // offset 0x24, size 0x4
};

class RPBowGameOverLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;        // offset 0xC, size 0x4
    s32 mAnimationState;          // offset 0x10, size 0x4
    RPSysLytAnmObj* mpUnkAnim;    // offset 0x14, size 0x4
    RPSysLytTextBox* mpTextBox1;  // offset 0x18, size 0x4
    RPSysLytTextBox* mpTextBox2;  // offset 0x1C, size 0x4
    RPSysMessage* mpMessage;      // offset 0x20, size 0x4
};

class RPBowStrikeLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x24
    RPSysLayout* mpLayout;         // offset 0xC, size 0x4
    s32 mAnimationState;           // offset 0x10, size 0x4
    RPSysLytAnmObj* mpStrikeAnim;  // offset 0x14, size 0x4
    RPSysLytTextBox* mpTextBox1;   // offset 0x18, size 0x4
    RPSysLytTextBox* mpTextBox2;   // offset 0x1C, size 0x4
    RPSysMessage* mpMessage;       // offset 0x20, size 0x4
};

class RPBowTutorialLayout : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual bool IsClosed();                           // at 0x28

    // total size: 0x30
    RPSysLayout* mpLayout;     // offset 0xC, size 0x4
    s32 mAnimationState;       // offset 0x10, size 0x4
    RPSysLytAnmObj* mpObj1;    // offset 0x14, size 0x4
    RPSysLytAnmObj* mpObj2;    // offset 0x18, size 0x4
    RPSysLytAnmObj* mpObj3;    // offset 0x1C, size 0x4
    RPSysMessage* mpMessage;   // offset 0x20, size 0x4
    nw4r::lyt::Pane* mpPane1;  // offset 0x24, size 0x4
    void* mpTutorialHelper;    // offset 0x28, size 0x4
    nw4r::lyt::Pane* mpPane2;  // offset 0x2C, size 0x4
};

//! @}

#endif
