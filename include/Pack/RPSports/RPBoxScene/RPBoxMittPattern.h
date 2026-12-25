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
 * @details The positions are tilts of the glove, -1 to 1 on each axis. See
 * RPBoxCtrlCpu::CalcMitt.
 */
struct RPBoxMitt {
    enum EState {
        EState_Hold, //!< Swings around its place
        EState_Move, //!< On the way to its next place
    };

    enum {
        EFlag_Arrive = 1 << 0, //!< Is at its next place
        EFlag_Close = 1 << 1,  //!< Not used, or already hit
        EFlag_Ready = 1 << 3,  //!< Held out, a punch scores
        EFlag_Hit = 1 << 4,    //!< Was hit in this frame, never read
    };

    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    nw4r::math::VEC3 mPos;           // at 0x20
    nw4r::math::VEC3 mStartPos;      // at 0x2C
    nw4r::math::VEC3 mEndPos;        // at 0x38
    nw4r::math::VEC3 mSwing;         // at 0x44
    f32 mRatio;                      // at 0x50, way to mEndPos, 0 to 1
    f32 mSpeed;                      // at 0x54, of mRatio, per game frame
    //! Game frames from the arrival to EFlag_Ready, negative when not used
    f32 mTime;                       // at 0x58
    f32 mPhase;                      // at 0x5C, of the swing, in half turns
    f32 mPhaseSpeed;                 // at 0x60, per real frame
    u16 mFlags;                      // at 0x64

    /**
     * @brief Tests whether the mitt is held out, so that a punch scores
     */
    BOOL IsReady() const {
        return !(mFlags & EFlag_Close) && (mFlags & EFlag_Ready);
    }
};

/**
 * @brief Decides where and when the trainer holds out the mitts
 * @details RPBoxCtrlCpu of the trainer owns it. A pattern holds out one mitt,
 * or both one after the other. The next pattern starts when the player has hit
 * them. There are five levels of patterns, the score decides which one is used.
 */
class RPBoxMittPattern {
public:
    static const int SIDE_MAX = 2;

    //! Points for a punch at a mitt that is held out
    static const s16 sHitScore;
    //! Points lost for a punch at the trainer
    static const s16 sMissScore;
    //! Points lost for a punch at a mitt that is not held out
    static const s16 sBadScore;

    enum EState {
        EState_Stop,
        EState_1,    //!< Never used
        EState_Wait, //!< Before the next pattern
        EState_Hold, //!< Runs a pattern until both mitts are done
    };

public:
    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    RPBoxMitt mMitts[SIDE_MAX];      // at 0x20
    u16 mWaitFrame;                  // at 0xF0, length of EState_Wait, 0
    //! Bit 0: the player made a mistake since Reset, never read
    u16 mFlags;                      // at 0xF2
    u8 mLevel;                       // at 0xF4, 0 to 4

public:
    RPBoxMittPattern();
    virtual ~RPBoxMittPattern() {} // at 0x8

    void Reset();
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
    void MakePlaces(int kind, int slideX, int slideY, f32* pX, f32* pY,
                    f32* pTimes);
    void MakePattern();
};

//! @}

#endif
