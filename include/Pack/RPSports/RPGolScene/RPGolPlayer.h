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
        EResult_OB,
        EResult_Water,
        EResult_GiveUp //!< No strokes are left
    };

public:
    RPGolPlayer();
    virtual ~RPGolPlayer(); // at 0x8

    /**
     * @brief Creates the avatar of a player
     *
     * @param player Player (0-3)
     */
    void Create(int player);
    void LoadResource();
    /**
     * @brief Moves the player to the tee of the hole
     */
    void Reset(int player);
    /**
     * @brief Moves the player to a tee of a training event
     *
     * @param keepPos Whether to keep the position and the direction
     * @param noError Whether to aim exactly at the pin
     */
    void SetupTee(BOOL keepPos, BOOL noError);
    /**
     * @brief Moves the player to the start of a shot
     *
     * @param retry Whether the last shot does not count
     */
    void SetupShot(BOOL retry);
    /**
     * @brief Gets the swing ready again
     */
    void ResetSwing();
    void Calc();
    /**
     * @brief Updates the models (also while the game is stopped)
     */
    void CalcModel();

    /**
     * @brief Sets the result of the shot and the start of the next one
     *
     * @param giveUp Whether no strokes are left
     * @param retry Whether the shot does not count
     */
    void SetResult(BOOL giveUp, BOOL retry);

    /**
     * @brief Turns the player while a button is held
     */
    void Turn(BOOL left, BOOL right);
    /**
     * @brief Lifts or lowers the club
     *
     * @return Always true
     */
    BOOL CalcAddress(BOOL address);
    /**
     * @brief Updates the swing
     *
     * @return Whether the club hits the ball
     */
    BOOL CalcSwing();
    void CalcSwingPose();
    BOOL IsSwingReady() const;
    void FinishSwing();
    f32 GetShotPower() const;
    void OnChangeClub();
    /**
     * @brief Lets the stance return to normal
     */
    void EndStance(bool enable);

    void SetHoleOut();
    /**
     * @brief Ends the hole with the most strokes that count
     */
    void SetMaxScore();
    /**
     * @brief Tests whether the next stroke reaches three times the par
     */
    BOOL IsMaxScore() const;

    /**
     * @brief Gets the controller of the player
     */
    EGG::CoreController* GetController() const;

    /**
     * @brief Starts the sounds that were requested with low priority
     */
    void StartLowSe();
    /**
     * @brief Starts the sounds that were requested
     */
    void StartRequestedSe();
    /**
     * @brief Requests a sound about the shot with low priority
     *
     * @param se Sound (index of mSeState)
     */
    void RequestLowSe(int se);
    /**
     * @brief Requests a sound about the shot, to start later
     *
     * @param se Sound (index of mSeState)
     */
    void RequestSe(int se);
    /**
     * @brief Starts a sound about the shot, unless it has started before
     *
     * @param se Sound (index of mSeState)
     */
    void StartSe(int se);

    /**
     * @brief Gets the distance from the ball to the pin
     */
    f32 GetPinDistance() const;
    /**
     * @brief Gets the distance from the ball to the pin on the ground plane
     */
    f32 GetPinDistanceXZ() const;

    /**
     * @brief Tests whether the player has used up the strokes of the hole
     */
    BOOL IsGiveUp() const {
        return unk7C == mScore + 2;
    }

    /**
     * @brief Tests whether the ball lies on the green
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
     * @brief Tests whether the ball lies where the putter is used
     */
    BOOL IsPutt() const {
        return IsOnGreen() ||
               mGroundAttr == RPGolKColManager::EAttribute_GreenEdge;
    }

    // TODO: What the value is
    bool IsUnk74() const {
        return 0.0f != unk74;
    }

private:
    void HoldAmbientSe();
    void PlaySe(int se);
    /**
     * @brief Tests whether the sound of a result has been requested
     */
    BOOL IsResultSe() const {
        return mSeState[4] != 0 || mSeState[5] != 0;
    }

    void SetupStance(BOOL retry);
    void CalcStance(BOOL force);
    void FindStance(RPGolVec3* pBallPos) const;
    void SetStance(const RPGolVec3& rBallPos, BOOL force);

    // NOTE: No symbols, because these are inlined
    inline RPGolVec2 GetStanceDir() const;
    inline BOOL FindFoot(const RPGolVec3& rBallPos, RPGolVec3* pFoot,
                         RPGolVec3* pNormal, f32* pAngle) const;
    inline void UpdateSideDir();
    inline void AimAt(const RPGolVec3& rDir);
    inline void AimAtPin(BOOL noError);
    inline f32 CalcStanceRate(f32 dist) const;

public:
    int mSeState[8];                 // at 0x4, 2 is requested, 3 is started
    int mResult;                     // at 0x24, see EResult
    RPGolAvatar* mpAvatar;           // at 0x28
    const EGG::ResTIMG* mpFaceImage; // at 0x2C, face of the player
    f32 mStanceRate;                 // at 0x30
    bool unk34;                      // at 0x34
    bool unk35;                      // at 0x35
    bool mIsMapZoomed;               // at 0x36, map shows only the green
    bool mIsHoleOut;                 // at 0x37
    bool unk38;                      // at 0x38, skill level of 80 or more
    f32 mShotAngle;                  // at 0x3C
    RPGolVec2 mShotDir;        // at 0x40, direction of the shot on the ground
    RPGolVec2 mSideDir;        // at 0x48, normal to the direction of the shot
    f32 mTurnSpeed;            // at 0x50
    RPGolVec3 mBallPos;        // at 0x54, start of the shot
    RPGolVec3 mNextPos;        // at 0x60, end of the shot
    u16 mGroundAttr;           // at 0x6C, ground attribute under the ball
    u16 mNextAttr;             // at 0x6E, ground attribute at the end
    int unk70;                 // at 0x70
    f32 unk74;                 // at 0x74
    int mScore;                // at 0x78, strokes on the current hole
    int unk7C;                 // at 0x7C
    u8 unk80;                  // at 0x80, RPSportsPlayerData::EHand
    int mChannel;              // at 0x84
    RPGolBall* mpBall;         // at 0x88
    RPGolSwing* mpSwing;       // at 0x8C
    f32 unk90;                 // at 0x90, pose of the swing
    RPGolVec3 mAvatarPos;      // at 0x94
    nw4r::math::QUAT unkA0;    // at 0xA0
    nw4r::math::QUAT unkB0;    // at 0xB0
    f32 unkC0;                 // at 0xC0, angle in degrees
    RPGolSystemSound* mpSound; // at 0xC4
    bool unkC8;                // at 0xC8
};

//! @}

#endif
