#ifndef RP_SPORTS_GOL_PLAYER_H
#define RP_SPORTS_GOL_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <egg/core.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolAvatar;
class RPGolBall;
class RPGolSwing;
class RPGolSystemSound;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief One player of a golf game
 *
 * RPGolPlayerManager owns the four players. A player has the avatar, the swing
 * and the score of the current hole, and points to a ball of RPGolBallManager.
 *
 * SetupShot puts the player next to the ball. The player then turns (Turn),
 * steps up to the ball (CalcAddress) and swings (CalcSwing). After the shot,
 * SetResult stores where the next one starts.
 */
class RPGolPlayer : public RPGolDebugObject {
public:
    /**
     * @brief How the last shot ended
     */
    enum EResult {
        EResult_None,
        EResult_Normal, //!< The ball lies on the course
        EResult_CupIn,
        EResult_OB, //!< The ball is lost, or did not stop in time
        EResult_Water,
        EResult_Again //!< The same shot again (putting training)
    };

    /**
     * @brief Sounds of the spectators about a shot
     */
    enum ESe {
        ESe_Applause,
        ESe_Admire,
        ESe_Cheer,
        ESe_BigCheer,
        ESe_Pity,
        ESe_Disappoint,
        ESe_Expect,
        ESe_HoleInOne,

        ESe_Max
    };

    /**
     * @brief States of a sound about the shot (mSeState)
     */
    enum ESeState {
        ESeState_None,
        ESeState_LowRequested, //!< Waits for StartLowSe
        ESeState_Requested,    //!< Waits for StartRequestedSe
        ESeState_Started,      //!< StartSe was called
    };

public:
    RPGolPlayer();
    virtual ~RPGolPlayer() {} // at 0x8

    void Create(int player);
    void LoadResource();
    void Reset(int player);
    void SetupTee(BOOL keepPos, BOOL noError);
    void SetupShot(BOOL retry);
    void ResetSwing();
    void Calc();
    void CalcModel();

    void SetResult(BOOL again, BOOL retry);

    void Turn(BOOL left, BOOL right);
    BOOL CalcAddress(BOOL address);
    BOOL CalcSwing();
    void CalcSwingPose();
    BOOL IsSwingReady() const;
    void FinishSwing();
    f32 GetShotPower() const;
    void OnChangeClub();
    void EndStance(bool quick);

    void SetHoleOut();
    void SetMaxScore();
    BOOL IsMaxScore() const;

    EGG::CoreController* GetController() const;

    void StartLowSe();
    void StartRequestedSe();
    void RequestLowSe(int se);
    void RequestSe(int se);
    void StartSe(int se);

    f32 GetPinDistance() const;
    f32 GetPinDistanceXZ() const;

    /**
     * @brief Tests whether the last shot cost a penalty stroke
     *
     * This holds after a ball out of bounds or in the water, until the next
     * shot of the player. The training games do not count strokes.
     */
    BOOL HasPenalty() const {
        return mNextScore == mScore + 2;
    }

    /**
     * @brief Tests whether the shot starts on the green
     */
    bool IsOnGreen() const {
        return mGroundAttr == RPGolKColManager::EAttribute_Green ||
               mGroundAttr == RPGolKColManager::EAttribute_CupSide ||
               mGroundAttr == RPGolKColManager::EAttribute_Cup;
    }

    // NOTE: The accessors have no symbols, but some code only matches with them
    const RPGolVec2& GetShotDir() const {
        return mShotDir;
    }
    const RPGolVec3& GetBallPos() const {
        return mBallPos;
    }

    /**
     * @brief Tests whether the shot starts on the green or its edge
     */
    BOOL IsPutt() const {
        return IsOnGreen() ||
               mGroundAttr == RPGolKColManager::EAttribute_GreenEdge;
    }

    /**
     * @brief Tests whether the player stands at the ball, or steps to or from
     * it
     */
    bool IsAddress() const {
        return 0.0f != mAddressRate;
    }

private:
    void HoldAmbientSe();
    void PlaySe(int se);

    void SetupStance(BOOL retry);
    void CalcStance(BOOL force);
    void FindStance(RPGolVec3* pAimPos) const;
    void SetStance(const RPGolVec3& rAimPos, BOOL force);

    // NOTE: No symbols, because these are inlined
    inline BOOL FindFoot(const RPGolVec3& rAimPos, RPGolVec3* pFoot,
                         RPGolVec3* pNormal, f32* pAngle) const;
    inline void UpdateSideDir();
    inline void AimAt(const RPGolVec3& rDir);
    inline void AimAtPin(BOOL noError);
    // Not marked inline: its constants come at its own place in .sdata2
    f32 CalcStanceRate(f32 dist) const;

public:
    int mSeState[ESe_Max];           // at 0x4, see ESeState
    int mResult;                     // at 0x24, see EResult
    RPGolAvatar* mpAvatar;           // at 0x28
    const EGG::ResTIMG* mpFaceImage; // at 0x2C, face of the player
    f32 mStanceRate;                 // at 0x30, share of the wait animations
    bool mIsWaitPose;                // at 0x34, false: mStanceRate goes to 0
    bool mIsQuickEnd;                // at 0x35, same, but faster (not a putter)
    bool mIsMapZoomed;               // at 0x36, map has zoomed in on the green
    bool mIsHoleOut;                 // at 0x37
    bool mIsLowSkill;                // at 0x38, skill level of 80 or less
    f32 mShotAngle;                  // at 0x3C, angle of mShotDir
    RPGolVec2 mShotDir;         // at 0x40, direction of the shot on the ground
    RPGolVec2 mSideDir;         // at 0x48, normal to the direction of the shot
    f32 mTurnSpeed;             // at 0x50, radians per frame, left is > 0
    RPGolVec3 mBallPos;         // at 0x54, start of the shot
    RPGolVec3 mNextPos;         // at 0x60, start of the next shot
    u16 mGroundAttr;            // at 0x6C, ground attribute at mBallPos
    u16 mNextAttr;              // at 0x6E, ground attribute at mNextPos
    int mNearTreeNum;           // at 0x70, trees around the ball
    f32 mAddressRate;           // at 0x74, 0 a step back, 1 at the ball
    int mScore;                 // at 0x78, strokes, with the current one
    int mNextScore;             // at 0x7C, mScore of the next shot
    u8 mHand;                   // at 0x80, RPSportsPlayerData::EHand
    int mChannel;               // at 0x84
    RPGolBall* mpBall;          // at 0x88
    RPGolSwing* mpSwing;        // at 0x8C
    f32 mSwingRate;             // at 0x90, place in the swing, from 0 to 1
    RPGolVec3 mAvatarPos;       // at 0x94
    nw4r::math::QUAT mBodyQuat; // at 0xA0, orientation of the body
    nw4r::math::QUAT mFootQuat; // at 0xB0, turns the feet to the ground
    f32 mPosture;               // at 0xC0, degrees, from -30 (high) to 30 (low)
    RPGolSystemSound* mpSound;  // at 0xC4
    bool unkC8;                 // at 0xC8, set to false, never read
};

//! @}

#endif
