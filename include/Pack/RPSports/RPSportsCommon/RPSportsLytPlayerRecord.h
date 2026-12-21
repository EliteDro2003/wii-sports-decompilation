#ifndef RP_SPORTS_RECORD_LYT_H
#define RP_SPORTS_RECORD_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief "pIRecord_00" layout: per-player name, skill and best record board
 * (RPSportsLytPlayerRecord.cpp)
 */
class RPSportsLytPlayerRecord : public RPSportsLayoutBase {
public:
    static const int PLAYER_MAX = 4;

    struct Row {
        nw4r::lyt::Pane* pBg;       // at 0x0
        nw4r::lyt::Pane* pBgL;      // at 0x4
        nw4r::lyt::Pane* pBgS;      // at 0x8
        nw4r::lyt::Pane* pTLineL;   // at 0xC
        nw4r::lyt::Pane* pTLineS;   // at 0x10
        nw4r::lyt::Pane* pRoot;     // at 0x14
        RPSysLytTextBox* pName;     // at 0x18
        RPSysLytTextBox* pNumBest;  // at 0x1C
        RPSysLytTextBox* pNumSkill; // at 0x20
        RPSysLytPicture* pBaseL;    // at 0x24
        RPSysLytPicture* pBaseS;    // at 0x28
        RPSysLytTextBox* pSkill;    // at 0x2C
        RPSysLytTextBox* pBest;     // at 0x30
    };

public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    RPSysLayout* mpLayout;     // at 0xC
    RPSysLytAnmObj* mpAnmIn;   // at 0x10
    RPSysLytAnmObj* mpAnmOut;  // at 0x14
    Row mRows[PLAYER_MAX];     // at 0x18
    RPSysMessage* mpMessage;   // at 0xE8
    nw4r::lyt::Pane* mpBLineL; // at 0xEC
    nw4r::lyt::Pane* mpBLineS; // at 0xF0
    s32 mState;                // at 0xF4
};

//! @}

#endif
