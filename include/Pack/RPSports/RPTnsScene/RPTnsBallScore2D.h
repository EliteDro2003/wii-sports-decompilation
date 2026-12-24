#ifndef RP_SPORTS_TNS_BALL_SCORE_2D_H
#define RP_SPORTS_TNS_BALL_SCORE_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallScore2D;

// NOTE: Only the class name RPTnsBallScore2D is official (from the unit name).
// The other names are guesses.

/**
 * @brief Row of balls that counts the games one team has won
 *
 * @details RPTnsBallScore2D owns one for each team. The row has as many places
 * as there are games to win. SetCount only stores the number. The new balls
 * appear with an animation and a sound at the next UpdateCount.
 */
class RPTnsBallScore2DItem : public RPTnsLytBase {
public:
    //! Maximum number of balls in the row
    static const int BALL_MAX = 3;

public:
    RPTnsBallScore2DItem(RPTnsBallScore2D* pParent, int side)
        : mFlags(0), mpParent(pParent) {
        mSide = side;
    }

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    void Show() {
        mFlags |= EFlag_Show;
    }
    void Hide() {
        mFlags &= ~EFlag_Show;
    }

    void SetCount(int count) {
        mCount = count;
    }
    inline void UpdateCount();
    /**
     * @brief Tests whether a new ball is still appearing
     */
    BOOL IsBallIn() const {
        return mFlags & EFlag_BallIn;
    }

private:
    enum EAnm {
        EAnm_Window, //!< Sets the window size, one per ball number
        EAnm_BallIn = EAnm_Window + BALL_MAX,

        EAnm_Max = EAnm_BallIn + BALL_MAX
    };

    enum EPane {
        EPane_Window,
        EPane_BallOff, //!< Empty places, one per ball number
        EPane_BallOn = EPane_BallOff + BALL_MAX, //!< Balls, one per number

        EPane_Max = EPane_BallOn + BALL_MAX
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        //! The in/out animation has finished. It is never read
        EFlag_Finished = 1 << 2,
        EFlag_BallIn = 1 << 3,   //!< A new ball is appearing
    };

private:
    RPSysLayout* mpLayout;               // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x24
    u32 mFlags;                          // at 0x40
    int mSide;                           // at 0x44, team
    int mCount;                          // at 0x48, games won
    int mShownCount;                     // at 0x4C, balls in the row
    RPTnsBallScore2D* mpParent;          // at 0x50
};

/**
 * @brief Number of games that each team has won, for a match
 *
 * @details RPTnsLayoutManager owns it. RPTnsRuleMatch sets the counts, and
 * RPTnsSequenceVs shows it between the points and adds the new balls.
 */
class RPTnsBallScore2D : public RPTnsLytBase {
public:
    RPTnsBallScore2D();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    void Show();
    void Hide();
    void SetCount(int side, int count);
    void UpdateCount();
    BOOL IsFinished();

    void SetBallNum(int num) {
        mBallNum = num;
    }
    int GetBallNum() const {
        return mBallNum;
    }

private:
    static const int SIDE_MAX = 2;

    RPTnsBallScore2DItem* mpItems[SIDE_MAX]; // at 0x8
    int mBallNum; // at 0x10, places in each row, the games to win
};

//! @}

#endif
