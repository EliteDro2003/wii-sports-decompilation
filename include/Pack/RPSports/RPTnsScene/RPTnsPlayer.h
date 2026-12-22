#ifndef RP_SPORTS_TNS_PLAYER_H
#define RP_SPORTS_TNS_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpModelRecord;
class RPGrpShadowTexture;
class RPSportsFaceChanger;
class RPSysEffect;
class RPTnsAvatarBase;
class RPTnsBall;
class RPTnsCtrl;
class RPTnsPlayerData;
class RPTnsPlayerMoveBase;
class RPTnsRacket;
class RPTnsSwing;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis player
 */
class RPTnsPlayer : public RP_DEBUG_STUB_2 {
public:
    RPTnsPlayer(int index);
    virtual ~RPTnsPlayer(); // at 0x8

    void LoadResource();

    void SetMove(RPTnsPlayerMoveBase* pMove);
    void SetSwing(RPTnsSwing* pSwing);
    void SetCtrl(RPTnsCtrl* pCtrl);
    void SetAvatar(RPTnsAvatarBase* pAvatar);

    void Reset();
    /**
     * @brief Resets the player for a new point
     */
    void StartPoint();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void DrawShadow();

    /**
     * @brief Converts a vector between the court and the player's own half
     */
    void Mirror(nw4r::math::VEC3* pOut, const nw4r::math::VEC3* pIn) const;

    /**
     * @brief Gets the position in the player's own half
     */
    const nw4r::math::VEC3* GetPos() const;
    const nw4r::math::VEC3* GetVelocity() const;

    /**
     * @brief Gets the bit of the court position that picks the end
     */
    int GetCourtEnd() const;
    /**
     * @brief Gets the bit of the court position that picks one of the two
     * players of an end
     */
    int GetFormation() const;

    /**
     * @brief Gets the player with this index XOR 1, 2 or 3
     *
     * @details XOR 2 is the partner, the others are the opponents.
     */
    RPTnsPlayer* GetPlayerXor3() const;
    RPTnsPlayer* GetPlayerXor1() const;
    RPTnsPlayer* GetPlayerXor2() const;

    /**
     * @brief Gets the ball that the player reacts to
     */
    RPTnsBall* GetBall() const;
    /**
     * @brief Gets the position of that ball, or zero
     */
    const nw4r::math::VEC3* GetBallPos() const;
    /**
     * @brief Tests whether the player's team hits the ball next
     */
    BOOL IsHitTeam() const;
    /**
     * @brief Gets the team of the player, whatever end it plays at
     */
    int GetTeam() const;

    void AddBall(RPTnsBall* pBall);
    void RemoveBall(RPTnsBall* pBall, BOOL isKeep);

public:
    void* mpSoundObject;                // at 0x4
    RPTnsAvatarBase* mpAvatar;          // at 0x8
    RPTnsPlayerMoveBase* mpMove;        // at 0xC
    RPTnsCtrl* mpCtrl;                  // at 0x10
    RPTnsSwing* mpSwing;                // at 0x14
    RPGrpShadowTexture* mpShadow;       // at 0x18
    RPTnsRacket* mpRacket;              // at 0x1C
    RPSportsFaceChanger* mpFaceChanger; // at 0x20
    RPGrpModelRecord* unk24;            // at 0x24
    RPGrpModelRecord* unk28;            // at 0x28
    int mDataIndex;                     // at 0x2C
    int mCtrlKind;                      // at 0x30
    int mMoveKind;                      // at 0x34
    RPTnsPlayerData* mpData;            // at 0x38
    BOOL mIsActive;                     // at 0x3C
    int mIndex;                         // at 0x40
    nw4r::math::VEC3 mPos;              // at 0x44, on the court
    RPUtlDir mDir;                      // at 0x50, on the court
    nw4r::math::VEC3 unk74;             // at 0x74
    int unk80;                          // at 0x80
    f32 unk84;                          // at 0x84
    f32 mWalkSpeed;                     // at 0x88
    f32 mJumpSpeed;                     // at 0x8C
    f32 unk90[(0xB4 - 0x90) / sizeof(f32)];
    f32 mReturnRate; // at 0xB4, how far to walk back after a shot (0-1)
    f32 unkB8;       // at 0xB8
    int unkBC;               // at 0xBC, 1 if the player serves, else 2
    u32 mFlags;              // at 0xC0
    void* unkC4;             // at 0xC4, ring list (0x14) of RPTnsBall*
    RPTnsBall* unkC8;        // at 0xC8
    RPTnsBall* unkCC;        // at 0xCC
    RPSysEffect* unkD0[6][2]; // at 0xD0
};

//! @}

#endif
