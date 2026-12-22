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
 * @brief Row of balls that counts the games one side has won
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
    /**
     * @brief Shows the new balls
     */
    inline void UpdateCount();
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
        EPane_BallOff,
        EPane_BallOn = EPane_BallOff + BALL_MAX,

        EPane_Max = EPane_BallOn + BALL_MAX
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
        EFlag_BallIn = 1 << 3,   //!< A new ball is appearing
    };

private:
    RPSysLayout* mpLayout;               // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x24
    u32 mFlags;                          // at 0x40
    int mSide;                           // at 0x44
    int mCount;                          // at 0x48
    int mShownCount;                     // at 0x4C
    RPTnsBallScore2D* mpParent;          // at 0x50
};

/**
 * @brief Number of games that each side has won
 */
class RPTnsBallScore2D : public RPTnsLytBase {
public:
    RPTnsBallScore2D();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Starts showing the layout
     */
    void Show();
    /**
     * @brief Starts hiding the layout
     */
    void Hide();
    /**
     * @brief Sets the number of games that one side has won
     * @details The new balls appear at the next UpdateCount.
     */
    void SetCount(int side, int count);
    /**
     * @brief Shows the new balls of each side
     */
    void UpdateCount();
    /**
     * @brief Tests whether every new ball has finished appearing
     */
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
    int mBallNum; // at 0x10, number of balls in each row
};

//! @}

#endif
