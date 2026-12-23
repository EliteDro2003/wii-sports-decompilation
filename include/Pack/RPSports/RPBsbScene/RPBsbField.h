#ifndef RP_SPORTS_BSB_FIELD_H
#define RP_SPORTS_BSB_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <revolution/GX.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAvatar;
class RPBsbBall;
class RPBsbFielderManager;
class RPBsbFielder;
class RPBsbSoundActor;
class RPGrpCaptureTexture;
class RPGrpShadowTexture;
class RPSysKokeshiIcon;

// NOTE: Only the class name RPBsbField is official (from the unit name). The
// rest are guesses.

/**
 * @brief Board of the stadium
 */
class RPBsbBoard : public RPUtlModelDebug {
public:
    RPBsbBoard() : mIsVisible(false) {}
    virtual ~RPBsbBoard(); // at 0x8

    /**
     * @brief Loads the model and the animations of its numbers
     */
    virtual void LoadAnm(const char* pFileName,
                         const char* pModelName); // at 0xC
    virtual void Load(const char* pFileName,
                      const char* pModelName); // at 0x10
    virtual void Reset();                      // at 0x14
    virtual void Calc();                       // at 0x18
    virtual void Draw();                       // at 0x1C

public:
    bool mIsVisible; // at 0x8
};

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
    RPUtlVec3 GetBatterPos(int team) const;
    /**
     * @brief Gets where a fielder stands
     *
     * @param no 1 = pitcher, or 0 for the home base
     */
    RPUtlVec3 GetPitchPos(int no);
    /**
     * @brief Gets where a batter stands
     *
     * @param side 0 = right-handed, 1 = left-handed
     */
    RPUtlVec3 GetBatPos(int side);
    /**
     * @brief Gets the position of a base
     *
     * @param base 0 = home
     */
    RPUtlVec3 GetBasePos(int base);
    RPUtlVec3 GetHomePos();

    /**
     * @brief Bounces a ball off the stadium
     *
     * @return Whether the ball touched something for the first time
     */
    BOOL CheckBall(Result* pResult, RPBsbBall* pBall);
    /**
     * @brief Tests whether a ball flies within an angle around the center
     *
     * @param angle Angle between the two sides in degrees
     */
    BOOL IsInAngle(RPBsbBall* pBall, f32 angle);
    /**
     * @brief Tests whether a position is between the bases
     */
    BOOL IsInfield(const nw4r::math::VEC3& rPos);
    /**
     * @brief Tests whether a position is in the field and far from the home
     * base
     */
    BOOL IsOutfield(const RPUtlVec3& rPos);
    /**
     * @brief Tests whether a position is behind the home base
     */
    bool IsBehindHome(const nw4r::math::VEC3& rPos);
    /**
     * @brief IsBehindHome with more distance
     */
    bool IsFarBehindHome(const nw4r::math::VEC3& rPos);

    // The three tests for foul balls differ only in the distance from the foul
    // lines
    /**
     * @brief Tests whether a ball on the ground is foul
     */
    BOOL IsFoulGround(const nw4r::math::VEC3& rPos);
    /**
     * @brief Tests whether a ball in the air is foul
     */
    BOOL IsFoulFly(const nw4r::math::VEC3& rPos);
    /**
     * @brief Tests whether a position is far outside of the foul lines
     */
    BOOL IsFarFoul(const nw4r::math::VEC3& rPos);

    void SetBatterShadow(RPBsbAvatar* pBatter);
    void SetPitcherShadow(RPBsbAvatar* pPitcher);
    /**
     * @brief Keeps the fielders above the ground
     */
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
    nw4r::math::VEC3 mScale;         // at 0x10
    nw4r::math::MTX34 mMtx;          // at 0x1C
    RPBsbSoundActor* mpSound;        // at 0x4C
    RPGrpShadowTexture* mpShadows[2]; // at 0x50, batter and pitcher
    f32 unk58;                       // at 0x58, volume of the cheers
    bool unk5C;                      // at 0x5C, whether to play the cheers
    RPBsbBoard* mpScreenBoard;       // at 0x60
    RPBsbBoard* mpScoreBoard;        // at 0x64
    RPGrpCaptureTexture* mpCapture;  // at 0x68
    int mCpuIndex[2];                // at 0x6C, Mii of the CPU players
    BOOL mIsCpu[2];                  // at 0x74
    RPSysKokeshiIcon* mpIcons[2];    // at 0x7C

private:
    /**
     * @brief Sets a TEV color of all materials of the stadium
     */
    void SetTevKColor(int idx, const GXColor& rColor);
    /**
     * @brief Keeps a fielder above the ground
     */
    void CollideFielder(RPBsbFielder* pFielder);
};

//! @}

#endif
