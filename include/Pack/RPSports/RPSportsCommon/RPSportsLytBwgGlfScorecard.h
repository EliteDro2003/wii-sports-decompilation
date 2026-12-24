#ifndef RP_SPORTS_COMMON_KOKESHI_LYT_H
#define RP_SPORTS_COMMON_KOKESHI_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Bowling and Golf scorecard with the players' Mii icons
 * (BwgGlfScorecard_00.brlyt)
 * @details The class name is from upstream's unit name. We first called it
 * RPSportsKokeshiLyt. The host I/O socket base sits at 0xC. The
 * constructor is inlined into the Bowling and Golf layout managers, which
 * store the vtable at 0x0 and the vtable + 0x30 at 0xC.
 */
class RPSportsLytBwgGlfScorecard : public RPSportsLayoutBase,
                                   public IRPSysHostIOSocket {
public:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

public:
    virtual ~RPSportsLytBwgGlfScorecard();

    virtual void Configure(); // at 0x8
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);         // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual void DrawFrontView();                            // at 0x20
    virtual bool IsClosed();                           // at 0x28

    /**
     * @brief Tests whether the layout is closed or about to close
     */
    bool IsClosing() const {
        return mState == 3 || mState == 0;
    }

private:
    //! One player's row on the scorecard
    struct Row {
        nw4r::lyt::Pane* pScorecard;     // at 0x0
        RPSysLytWindow* pPlayerColor;    // at 0x4
        nw4r::lyt::Pane* pFace;          // at 0x8
        RPSysLytTextBox* pScore;         // at 0xC
        RPSysLytTextBox* pScoreSD;       // at 0x10
        nw4r::lyt::Pane* pRecord;        // at 0x14
        nw4r::lyt::Pane* pRanking;       // at 0x18
        RPSysKokeshiIcon* pIcon;         // at 0x1C
        RPSysLytAnmObj* pJumpAnm;        // at 0x20
        RPSysEffect* pEffect;            // at 0x24
        RPSysLytTextBox* pRankingText;   // at 0x28
        RPSysLytTextBox* pRankingTextSD; // at 0x2C
        nw4r::lyt::Pane* pRank;          // at 0x30
        RPSysLytAnmObj* pBlinkAnm;       // at 0x34
    };

    RPSysLayout* mpLayout;             // at 0x10
    nw4r::lyt::Pane* mpPlayerRoot;     // at 0x14
    Row mRows[4];                      // at 0x18
    RPSysKokeshiIcon* mpIcons[4];      // at 0xF8
    bool mRecordVisible[4];            // at 0x108
    bool mRankVisible[4];              // at 0x10C
    s32 mPlayerNum;                    // at 0x110
    s32 mState;                        // at 0x114
    u32 mUnk118;                       // at 0x118
    bool mRankingVisible[4];           // at 0x11C
    RPSysLytAnmObj* mpInAnm[3];        // at 0x120
    RPSysLytAnmObj* mpOutAnm[3];       // at 0x12C
    nw4r::lyt::Pane* mpRootPanes[3];   // at 0x138
};

//! @}

#endif
