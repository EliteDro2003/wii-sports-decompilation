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
    virtual ~RPGolPlayer(); // at 0x8

    /**
     * @brief Gets the controller of the player
     */
    EGG::CoreController* GetController() const;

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

    // TODO: What the value is
    bool IsUnk74() const {
        return 0.0f != unk74;
    }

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
    bool unk80;                // at 0x80, selects the first model of the clubs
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
