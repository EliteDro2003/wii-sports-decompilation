#ifndef RP_SPORTS_GOL_PLAYER_H
#define RP_SPORTS_GOL_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <egg/core.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief One player of a golf game
 */
class RPGolPlayer : public RPGolDebugObject {
public:
    virtual ~RPGolPlayer(); // at 0x8

    /**
     * @brief Gets the controller of the player
     */
    EGG::CoreController* GetController() const;

    /**
     * @brief Tests whether the player has used up the strokes of the hole
     */
    BOOL IsGiveUp() const {
        return unk7C == mScore + 2;
    }

    // TODO: What the value is
    bool IsUnk74() const {
        return 0.0f != unk74;
    }

public:
    // TODO: not mapped yet
    char unk4[0x2C - 0x4];           // at 0x4
    const EGG::ResTIMG* mpFaceImage; // at 0x2C, face of the player
    char unk30[0x37 - 0x30];
    bool mIsHoleOut;       // at 0x37
    char unk38[0x40 - 0x38];
    RPGolVec2 mShotDir;    // at 0x40, direction of the shot on the ground
    char unk48[0x54 - 0x48];
    RPGolVec3 mBallPos; // at 0x54, start of the shot
    char unk60[0x6C - 0x60];
    u16 mGroundAttr; // at 0x6C, ground attribute under the ball
    char unk6E[0x74 - 0x6E];
    f32 unk74;             // at 0x74
    int mScore;            // at 0x78, strokes on the current hole
    int unk7C;             // at 0x7C
    bool unk80;            // at 0x80, selects the first model of the clubs
    int mChannel;          // at 0x84
    char unk88[0xCC - 0x88];
};

//! @}

#endif
