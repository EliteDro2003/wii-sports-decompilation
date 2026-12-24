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
 * @brief Board of the stadium, one of the two in RPBsbField::EBoard
 * @details Load is for a board without numbers, LoadAnm for the scoreboard.
 */
class RPBsbBoard : public RPUtlModelDebug {
public:
    RPBsbBoard() : mIsVisible(false) {}
    virtual ~RPBsbBoard(); // at 0x8

    virtual void LoadAnm(const char* pFileName,
                         const char* pModelName); // at 0xC
    virtual void Load(const char* pFileName,
                      const char* pModelName); // at 0x10
    virtual void Reset();                      // at 0x14
    virtual void Calc();                       // at 0x18
    virtual void Draw();                       // at 0x1C

public:
    bool mIsVisible; // at 0x8, whether Draw shows it
};

/**
 * @brief Stadium
 * @details RPBsbSequenceManager owns it, in the game and in the training. It
 * has the model, the collision model, the boards, the shadows of the batter and
 * the pitcher, and the sound of the crowd. It also knows the places on the
 * field.
 *
 * The home base is at the origin. The X axis goes to third base and the Z axis
 * to first base, so these two axes are the foul lines. Y points up.
 */
class RPBsbField : public RPBsbKCol, public RPUtlModelDebug {
public:
    /**
     * @brief Parts of the collision model (RPBsbKCol::Result::attribute)
     * @details The ball flies through the last four, see Check.
     */
    enum EAttribute {
        EAttribute_HomeBase = 1,
        EAttribute_Base,      //!< First to third base, both tests ignore them
        EAttribute_Dirt,      //!< Dirt in fair territory
        EAttribute_FoulDirt,  //!< Dirt in foul territory
        EAttribute_Wall,      //!< Fence and other walls
        EAttribute_Grass,     //!< Grass in fair territory
        EAttribute_FoulGrass, //!< Grass in foul territory
        EAttribute_FoulPole,
        EAttribute_Stand,     //!< Seats
        EAttribute_OuterWall, //!< High wall around the seats
        EAttribute_FairEdge,  //!< Edge of the field behind the outfield fence
        EAttribute_FoulEdge,  //!< Edge of the field around the foul territory
    };

    /**
     * @brief The two boards, only one is visible
     */
    enum EBoard {
        EBoard_Screen, //!< Screen, with a captured picture for two players
        EBoard_Score,  //!< Scoreboard
    };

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

    RPUtlVec3 GetBenchPos(int team) const;
    RPUtlVec3 GetFielderPos(int position);
    RPUtlVec3 GetBatterBoxPos(int side);
    RPUtlVec3 GetBasePos(int base);
    RPUtlVec3 GetHomePos();

    BOOL CheckBall(Result* pResult, RPBsbBall* pBall);
    BOOL IsInAngle(RPBsbBall* pBall, f32 angle);
    BOOL IsInfield(const nw4r::math::VEC3& rPos);
    BOOL IsOutfield(const RPUtlVec3& rPos);
    bool IsBehindHome(const nw4r::math::VEC3& rPos);
    bool IsFarBehindHome(const nw4r::math::VEC3& rPos);

    // The three tests for foul balls differ only in the distance from the foul
    // lines
    BOOL IsFoulGround(const nw4r::math::VEC3& rPos);
    BOOL IsFoulFly(const nw4r::math::VEC3& rPos);
    BOOL IsFarFoul(const nw4r::math::VEC3& rPos);

    void SetBatterShadow(RPBsbAvatar* pBatter);
    void SetPitcherShadow(RPBsbAvatar* pPitcher);
    void CollideFielders(RPBsbFielderManager* pManager);
    void HideShadow(int no);

    void CreateIcons();
    void SetBoardScore(BOOL visible, int team, int inning, int score);
    void SetBoardType(int type);
    void SetBoardCpu(int team, BOOL isCpu);
    void SetBoardCpuIndex(int team, int cpu);
    void SetBoardCapture();

public:
    nw4r::math::VEC3 mScale;          // at 0x10
    nw4r::math::MTX34 mMtx;           // at 0x1C
    RPBsbSoundActor* mpSound;         // at 0x4C, for the cheers
    RPGrpShadowTexture* mpShadows[2]; // at 0x50, batter and pitcher
    f32 mCheerVolume;                 // at 0x58, the crowd gets there slowly
    bool mIsCheerOn;                  // at 0x5C, off from the result table on
    RPBsbBoard* mpScreenBoard;        // at 0x60
    RPBsbBoard* mpScoreBoard;         // at 0x64
    RPGrpCaptureTexture* mpCapture;   // at 0x68, picture for mpScreenBoard
    // The first batter of each team, his face is on the scoreboard
    int mCpuIndex[2];             // at 0x6C, Mii in the CPU data
    BOOL mIsCpu[2];               // at 0x74
    RPSysKokeshiIcon* mpIcons[2]; // at 0x7C, NULL in the training

private:
    void SetTevKColor(int idx, const GXColor& rColor);
    void CollideFielder(RPBsbFielder* pFielder);
};

//! @}

#endif
