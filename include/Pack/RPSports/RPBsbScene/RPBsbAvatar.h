#ifndef RP_SPORTS_BSB_AVATAR_H
#define RP_SPORTS_BSB_AVATAR_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiOverloadInfo.h>
#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbCtrl;
class RPBsbField;
class RPBsbModelAnm;
class RPBsbSound3DActor;
class RPBsbSoundActor;
class RPSportsFaceChanger;
class RPUtlKokeshi;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class of the players on the field (batter, fielder, pitcher)
 * @details The sequences and their managers create the players. The order is:
 * SetTeam, LoadResource (creates the Mii, RPBsbFielder::CreateKokeshi does this
 * for a fielder), Create (loads the models), Reset.
 *
 * In each frame there are two parts:
 * 1. Move (RPBsbBatter::CalcSwing for a batter) runs the current state, moves
 *    the player and poses the body.
 * 2. CalcFace calls CalcLookPos and CalcParts, and draws the models.
 *
 * The head turns to mLookPos: CalcLookPos chooses the point, CalcLookRatio
 * blends the turn in and out, and GetHeadMtx gives the matrix of the head.
 *
 * A left-handed player is a mirrored model. MirrorMtx turns the matrix of a
 * joint into a normal one and back.
 */
class RPBsbAvatar : public RPUtlBaseSequence, public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief Constructor
     *
     * @param unk 6 for a batter and 7 for a fielder. Not used, the purpose is
     * unknown.
     */
    explicit RPBsbAvatar(int unk);
    virtual ~RPBsbAvatar(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void CalcFace();     // at 0x34
    virtual void CalcView();     // at 0x38
    virtual void CalcLookPos();  // at 0x3C
    virtual void CalcParts();    // at 0x40

    RPGrpHandle LoadAnm();
    void RegistAnm(u32 idx, const char* pName, RPGrpHandle handle);
    void CreateFaceChanger();

    BOOL IsOfficial();
    const wchar_t* GetName();
    void SetupGenInfo(RPSysKokeshiGenInfo* pInfo);
    void SetupOverloadInfo(RPSysKokeshiOverloadInfo* pInfo);

    void InitCpuBatHand();
    void InitCpuHand();
    void SetTeam(int team, int channel);

    void SetModelMtx(const nw4r::math::VEC3& rScale,
                     const nw4r::math::MTX34& rMtx);
    void SetGround(const RPBsbKCol::Result& rResult);
    void CalcAnm(f32 step);

    void CalcLookMtx(const nw4r::math::MTX34& rBase, nw4r::math::MTX34* pOut);
    void CalcLookRatio(f32 step);
    void GetHeadMtx(EGG::Matrix34f* pOut);
    void GetHeadMtx(const nw4r::math::MTX34& rBase, EGG::Matrix34f* pOut);

    void SetSide(int side);
    void SetCtrl(RPBsbCtrl* pCtrl);

    RPUtlVec3 GetPos();
    void SetPos(const RPUtlVec3& rPos);

    void MirrorMtx(nw4r::math::MTX34* pMtx, int col);

    void Draw();
    void SetFaceBlink();
    void SetFaceNormal();

    void EntryBody();
    void EntryLeftHand();
    void EntryRightHand();

    void SetMtx(const EGG::Matrix34f& rMtx) {
        mMtx = rMtx;
    }

public:
    BOOL mIsOfficial; // at 0x30, CPU player with a Mii of the Mii Channel
    BOOL mIsCpu;      // at 0x34, FALSE when the Mii is the one of the player
    s32 mCpuID;       // at 0x38, number for RPSportsCpuData::FindBsb
    int mCpuIndex;    // at 0x3C, index of the CPU player's Mii
    RPUtlKokeshi* mpKokeshi;            // at 0x40
    RPSportsFaceChanger* mpFaceChanger; // at 0x44
    RPBsbModelAnm* mpModelAnm;          // at 0x48
    void* unk4C;                        // at 0x4C, set to NULL, never read
    RPBsbCtrl* mpCtrl;                  // at 0x50
    RPBsbBall* mpBall;                  // at 0x54
    RPBsbField* mpField;                // at 0x58, only set for fielders
    RPBsbSound3DActor* mpSound3D;       // at 0x5C
    RPBsbSoundActor* mpSound;           // at 0x60
    RPBsbKCol::Result* mpGround;        // at 0x64, what the feet touch
    void* unk68;                        // at 0x68, set to NULL, never read
    int mSide;                          // at 0x6C, set by SetSide, never read
    nw4r::math::VEC3 mOffset;           // at 0x70, from GetPos to mMtx
    EGG::Matrix34f mMtx;                // at 0x7C
    EGG::Matrix34f unkAC;               // at 0xAC, set by Reset, never read
    RPUtlVec3 mHomePlatePos;            // at 0xDC
    nw4r::math::VEC3 mCameraPos; // at 0xE8, the player may look at it
    bool mIsVisible;             // at 0xF4, whether to draw the models
    u8 mIsLeftHanded;            // at 0xF5
    bool mIsCpuTeam;             // at 0xF6
    u8 mViewNum;                 // at 0xF7, number of views to allocate
    int mLeftWristJoint;         // at 0xF8
    int mRightWristJoint;        // at 0xFC
    int mBodyJoint;              // at 0x100, chest or root
    int mTeam;                   // at 0x104
    u32 mRemoteFlag;             // at 0x108, remotes that play the sounds
    //! Only set in a game: 0 to 17 for the batters and the fielders (the same
    //! person has one number), 18 and 19 for the pitchers
    int mPlayerNo;    // at 0x10C
    int mTeamColor;   // at 0x110, only used for the gear of the catcher
    int mPosition;    // at 0x114, 0 for a batter, 1 pitcher, 2 catcher...
    f32 mTimeStep;    // at 0x118, frames that the last Move took
    int mStateStep;   // at 0x11C, step inside the current state
    f32 mStateTimer;  // at 0x120, time in the state or step, or time left
    bool mIsLooking;  // at 0x124, whether the head turns to mLookPos
    f32 mLookRatio;   // at 0x128, 1 = head faces mLookPos
    f32 unk12C;       // at 0x12C, the members up to 0x144 are never read
    f32 unk130;       // at 0x130
    f32 unk134;       // at 0x134
    f32 unk138;       // at 0x138
    f32 unk13C;       // at 0x13C
    f32 unk140;       // at 0x140
    f32 unk144;       // at 0x144
    RPUtlVec3 mLookPos; // at 0x148
    bool mIsFaceDirty;  // at 0x154, set by Move, cleared by CalcFace
    char UNK_0x158[0x164 - 0x158];
};

//! @}

#endif
