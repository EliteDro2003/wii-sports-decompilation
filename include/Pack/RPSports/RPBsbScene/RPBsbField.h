#ifndef RP_SPORTS_BSB_FIELD_H
#define RP_SPORTS_BSB_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAvatar;
class RPBsbBall;
class RPBsbFielderManager;
class RPBsbSoundActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Stadium
 */
class RPBsbField : public RPBsbKCol, public RPUtlModelDebug {
public:
    RPBsbField();
    virtual ~RPBsbField(); // at 0x8

    virtual BOOL Check(Result* pResult, const nw4r::math::VEC3* pPos,
                       f32 radius); // at 0xC
    virtual void Create();          // at 0x10

    virtual void LoadResource(); // at 0x20
    virtual void Reset();        // at 0x24
    virtual void Calc();         // at 0x28
    virtual void CalcView();     // at 0x2C
    virtual void Draw();         // at 0x30

    /**
     * @brief Gets where the batter stands
     */
    nw4r::math::VEC3 GetBatterPos(int team) const;
    RPUtlVec3 GetPitchPos(int no);
    /**
     * @brief Gets where a batter stands
     *
     * @param side 0 = right-handed, 1 = left-handed
     */
    RPUtlVec3 GetBatPos(int side);
    RPUtlVec3 GetHomePos();

    /**
     * @brief Bounces a ball off the stadium
     */
    BOOL CheckBall(Result* pResult, RPBsbBall* pBall);
    /**
     * @brief Tests whether a ball flies within an angle around the center
     *
     * @param angle Angle in degrees
     */
    BOOL IsInAngle(RPBsbBall* pBall, f32 angle);
    /**
     * @brief Tests whether a position is behind the home base
     */
    bool IsBehindHome(const nw4r::math::VEC3& rPos);
    BOOL IsFoulGround(const nw4r::math::VEC3& rPos);
    BOOL IsFoulFly(const nw4r::math::VEC3& rPos);

    void SetBatterShadow(RPBsbAvatar* pBatter);
    void SetPitcherShadow(RPBsbAvatar* pPitcher);
    void SetFielderShadows(RPBsbFielderManager* pManager);
    /**
     * @brief Hides a shadow
     *
     * @param no 0 = batter, 1 = pitcher
     */
    void HideShadow(int no);

    void CreateBoard();
    /**
     * @brief Shows one number on the scoreboard
     *
     * @param lit Whether to light the number
     * @param inning Inning, or 4 for the total
     */
    void SetBoardScore(BOOL lit, int team, int inning, int score);
    /**
     * @brief Shows one of the two scoreboards
     */
    void SetBoardType(int type);
    void SetBoardCpu(int team, BOOL isCpu);
    void SetBoardCpuIndex(int team, int cpu);
    void SetBoardCapture();

public:
    nw4r::math::VEC3 mScale;       // at 0x10
    nw4r::math::MTX34 mMtx;        // at 0x1C
    RPBsbSoundActor* mpSound;      // at 0x4C
    void* unk50;                   // at 0x50
    void* unk54;                   // at 0x54
    f32 unk58;                     // at 0x58
    bool unk5C;                    // at 0x5C
    int unk60;                     // at 0x60
    int unk64;                     // at 0x64
    int unk68;                     // at 0x68
    // TODO: The members below come in pairs (one per view?)
    int unk6C[2];                  // at 0x6C
    int unk74[2];                  // at 0x74
    int unk7C[2];                  // at 0x7C
};

//! @}

#endif
