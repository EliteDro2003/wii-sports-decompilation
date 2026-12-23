#ifndef RP_SPORTS_BOX_MITT_PATTERN_H
#define RP_SPORTS_BOX_MITT_PATTERN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the name RPBoxMittPattern is official (from the unit name). The
// rest are guesses.

/**
 * @brief One of the mitts of the trainer
 */
struct RPBoxMitt {
    enum EState {
        EState_Hold, //!< At its place, may swing
        EState_Move, //!< On the way to its next place
    };

    enum {
        EFlag_Arrive = 1 << 0, //!< Is at its next place
        EFlag_Close = 1 << 1,  //!< Not used, or already hit
        EFlag_Ready = 1 << 3,  //!< A punch counts
        EFlag_Hit = 1 << 4,    //!< Was hit in this frame
    };

    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    nw4r::math::VEC3 mPos;           // at 0x20
    nw4r::math::VEC3 mStartPos;      // at 0x2C
    nw4r::math::VEC3 mEndPos;        // at 0x38
    nw4r::math::VEC3 mSwing;         // at 0x44
    f32 mRatio;                      // at 0x50
    f32 mSpeed;                      // at 0x54
    f32 mTime;                       // at 0x58, frames until EFlag_Ready
    f32 mPhase;                      // at 0x5C, of the swing, -1 to 1
    f32 mPhaseSpeed;                 // at 0x60
    u16 mFlags;                      // at 0x64

    /**
     * @brief Tests whether a punch counts
     */
    BOOL IsReady() const {
        return !(mFlags & EFlag_Close) && (mFlags & EFlag_Ready);
    }
};

/**
 * @brief Decides where the trainer holds the mitts
 */
class RPBoxMittPattern {
public:
    static const int SIDE_MAX = 2;

    //! Points for a hit
    static const s16 sHitScore;
    //! Points lost when action 13 of the boxer happens (guess)
    static const s16 sMissScore;
    //! Points lost for a punch at a mitt that is not ready
    static const s16 sBadScore;

    enum EState {
        EState_Stop,
        EState_1,
        EState_Wait, //!< Before the next pattern
        EState_Hold, //!< Waits for the punches
    };

public:
    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    RPBoxMitt mMitts[SIDE_MAX];      // at 0x20
    u16 mWaitFrame;                  // at 0xF0
    u16 unkF2;                       // at 0xF2, bit 0 is a mistake (guess)
    u8 mLevel;                       // at 0xF4, 0 to 4

public:
    RPBoxMittPattern();
    virtual ~RPBoxMittPattern() {} // at 0x8

    void Reset();
    /**
     * @brief Updates the mitts
     *
     * @param score Score of the player, sets the level
     */
    void Calc(u16 score);

    BOOL IsStop() const {
        return mStateMgr.GetState() == EState_Stop ||
               mStateMgr.GetNextState() == EState_Stop;
    }

    RPBoxMitt& GetMitt(u8 side) {
        return mMitts[side];
    }
    BOOL IsReady(u8 side) const {
        return mMitts[side].IsReady();
    }

private:
    /**
     * @brief Picks the places and times of the mitts
     *
     * @param kind How the mitts are placed, 0 to 6
     * @param slideX How far the mitts are apart, 0 to 2
     * @param slideY How far one is above the other, 0 to 2
     * @param[out] pX Place of both mitts
     * @param[out] pY Place of both mitts
     * @param[out] pTimes Time of both mitts, negative for one that is not used
     */
    void MakePlaces(int kind, int slideX, int slideY, f32* pX, f32* pY,
                    f32* pTimes);
    /**
     * @brief Starts the next pattern
     */
    void MakePattern();
};

//! @}

#endif
