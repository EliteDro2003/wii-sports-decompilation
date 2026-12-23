#ifndef RP_SPORTS_GOL_LAYOUT_ARG_H
#define RP_SPORTS_GOL_LAYOUT_ARG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Values that the golf layouts show
 * @details The first part is the same structure that Bowling and the layouts
 * in RPSportsCommon use.
 */
class RPGolLayoutArg : public RPSportsLayoutArg {
public:
    static const int PLAYER_MAX = 4;
    static const int HOLE_MAX = 9;
    static const int SHOT_MAX = 10;

    /**
     * @brief What the ball counter and the distance line show
     */
    //! Icons of the ball counter (mBalls)
    enum EBall {
        EBall_None,   //!< Not played yet
        EBall_Used,   //!< Played (Onepat)
        EBall_Miss,   //!< No points, or off the green
        EBall_Hit,    //!< Points, or on the green
        EBall_Best,   //!< Full points, or in the cup
        EBall_Current //!< The next ball (Onepat)
    };

    //! Icons of the place where the ball lies (mLie)
    enum ELie {
        ELie_Green,
        ELie_GreenEdge,
        ELie_Fairway,
        ELie_Rough,
        ELie_Bunker,
        ELie_OB,
        ELie_Water,
        ELie_None //!< Off the green in the training games
    };

    enum EMode {
        EMode_Hole,    //!< Distance to the hole, in whole units
        EMode_Green,   //!< Distance to the hole, with a decimal
        EMode_Target,  //!< Five balls, no distance
        EMode_HoleInfo //!< Number and par of the hole, no balls
    };

    //! Results from here on are names (albatross, eagle...), not numbers
    static const int RESULT_NAME = 1000;

public:
    RPGolLayoutArg()
        : mIsWindChanged(false),
          mPadFrame(1),
          mIsWindVisible(true),
          mIsContour(false),
          mExplainAnm(0),
          mIsMapVisible(true) {}

    /**
     * @brief Gets the wind speed, in the unit of the region
     */
    f32 GetWindSpeed() const;
    /**
     * @brief Gets the distance to the pin, in the unit of the region
     */
    f32 GetPinDistance() const;
    /**
     * @brief Gets the length of the shot, in the unit of the region
     */
    f32 GetShotDistance() const;
    /**
     * @brief Sets the length of the shot
     *
     * @return Ten times the length in feet, rounded, or -9999 if the region
     * does not use feet
     */
    int SetShotDistance(f32 dist);

    int GetPlayerNum() const {
        return playerNum;
    }
    int GetMode() const {
        return mMode;
    }
    int GetLie() const {
        return mLie;
    }

public:
    int mMode;                         // at 0x34, see EMode
    bool mIsHideMap;                   // at 0x38
    int mClub;                         // at 0x3C
    bool mSide;                        // at 0x40, 0 or 1 by the player's hand
    u8 mBalls[SHOT_MAX];               // at 0x41
    f32 mWindSpeed;                    // at 0x4C
    f32 mPinDistance;                  // at 0x50
    f32 mShotDistance;                 // at 0x54
    int mResult;                       // at 0x58
    int mHoleNo;                       // at 0x5C
    int mPar;                          // at 0x60
    int mTargetPoint;                  // at 0x64
    // Set when the ball is on the green (RPGolPlayerManager)
    bool mIsFeet;                      // at 0x68
    int mShotNo;                       // at 0x6C
    int mStartPoint;                   // at 0x70
    int mGiveUpScore;                  // at 0x74
    bool mIsTryAgain;                  // at 0x78
    int mLie;                          // at 0x7C
    bool mIsOutOfRange;                // at 0x80
    u8 mPars[HOLE_MAX];                // at 0x81
    int mHoleNum;                      // at 0x8C
    u8 mScores[PLAYER_MAX][HOLE_MAX];  // at 0x90
    bool mIsAButton;                   // at 0xB4
    int mStartHole;                    // at 0xB8
    bool mIsWindChanged;               // at 0xBC
    int mPadFrame;                     // at 0xC0
    bool mIsWindVisible;               // at 0xC4
    bool mIsContour;                   // at 0xC5
    int mExplainAnm;                   // at 0xC8
    bool mIsMapVisible;                // at 0xCC
};

//! @}

#endif
