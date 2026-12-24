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
 * @details RPGolLayoutManager owns the only one and passes it to each layout.
 * The sequences, the player and its manager, the club manager and the field
 * manager write into it. The first part is the same structure that Bowling and
 * the layouts in RPSportsCommon use.
 */
class RPGolLayoutArg : public RPSportsLayoutArg {
public:
    static const int PLAYER_MAX = 4;
    static const int HOLE_MAX = 9;
    static const int SHOT_MAX = 10;

    //! Icons of the ball counter (mBalls)
    enum EBall {
        EBall_None,   //!< Not played yet
        EBall_Used,   //!< Lost (Onepat)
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

    //! What the shot information shows, named after the sequences
    enum EMode {
        EMode_Target,  //!< Ten balls and the points
        EMode_Nearpin, //!< Ten balls and the total distance
        EMode_Onepat,  //!< Five balls
        EMode_Stroke   //!< Number and par of the hole, no balls
    };

    //! Pictures of the explanation (mExplainAnm)
    enum EExplainAnm {
        EExplainAnm_Swing, //!< Practice swing
        EExplainAnm_Shot   //!< Shot
    };

    //! Results from here on are names: 1001 is an albatross, 1002 an eagle, and
    //! so on up to 1007 for a triple bogey. Lower ones are numbers
    static const int RESULT_NAME = 1000;

public:
    RPGolLayoutArg()
        : mIsWindChanged(false),
          mPadFrame(1),
          mIsWindVisible(true),
          mIsContour(false),
          mExplainAnm(EExplainAnm_Swing),
          mIsMapVisible(true) {}

    f32 GetWindSpeed() const;
    f32 GetTrainingTotal() const;
    f32 GetPinDistance() const;
    int SetPinDistance(f32 dist);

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
    int mMode;                        // at 0x34, EMode
    bool mIsHideInfo;                 // at 0x38, hides all shot information
    int mClub;                        // at 0x3C, RPGolClubManager::EClub
    bool mSide;                       // at 0x40, 1 for a right-handed player
    u8 mBalls[SHOT_MAX];              // at 0x41, EBall, in Onepat from the end
    f32 mWindSpeed;                   // at 0x4C, 0 to 15
    f32 mTrainingTotal;               // at 0x50, points, or meters in Nearpin
    f32 mPinDistance;                 // at 0x54, ball to pin, ten per meter
    int mResult;                      // at 0x58, to par, or see RESULT_NAME
    int mHoleNo;                      // at 0x5C
    int mPar;                         // at 0x60
    int mTargetPoint;                 // at 0x64, points of the last shot
    bool mIsFeet;                     // at 0x68, feet or meters, not yards
    int mShotNo;                      // at 0x6C
    int mStartPoint;                  // at 0x70, training: shot or hole number
    int mGiveUpScore;                 // at 0x74, to par
    bool mIsTryAgain;                 // at 0x78
    int mLie;                         // at 0x7C, ELie
    bool mIsOutOfRange;               // at 0x80, text instead of the distance
    u8 mPars[HOLE_MAX];               // at 0x81
    int mHoleNum;                     // at 0x8C, holes of this game
    u8 mScores[PLAYER_MAX][HOLE_MAX]; // at 0x90, strokes
    bool mIsAButton;                  // at 0xB4, shows the A button icon
    int mStartHole;                   // at 0xB8, index of the first hole
    bool mIsWindChanged;              // at 0xBC, plays the wind animation
    int mPadFrame;                    // at 0xC0, see UpdateLayout of the clubs
    bool mIsWindVisible;              // at 0xC4
    bool mIsContour;                  // at 0xC5, legend of the green grid
    int mExplainAnm;                  // at 0xC8, EExplainAnm
    bool mIsMapVisible;               // at 0xCC
};

//! @}

#endif
