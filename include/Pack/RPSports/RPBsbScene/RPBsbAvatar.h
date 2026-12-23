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
 */
class RPBsbAvatar : public RPUtlBaseSequence, public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief Constructor
     *
     * @param unk 6 for a batter and 7 for a fielder, not used
     */
    explicit RPBsbAvatar(int unk);
    virtual ~RPBsbAvatar(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    /**
     * @brief Updates the expression of the Mii
     */
    virtual void CalcFace(); // at 0x34
    /**
     * @brief Hides the models that are outside of the view
     */
    virtual void CalcView(); // at 0x38
    virtual void VF_0x3C();  // at 0x3C
    virtual void VF_0x40();  // at 0x40

    /**
     * @brief Loads the file with the animations
     */
    RPGrpHandle LoadAnm();
    /**
     * @brief Adds an animation of the body
     */
    void RegistAnm(u32 idx, const char* pName, RPGrpHandle handle);
    void CreateFaceChanger();

    /**
     * @brief Tests whether the Mii belongs to the player's own console
     */
    BOOL IsOfficial();
    const wchar_t* GetName();
    /**
     * @brief Chooses the Mii of a player or a CPU player
     */
    void SetupGenInfo(RPSysKokeshiGenInfo* pInfo);
    void SetupOverloadInfo(RPSysKokeshiOverloadInfo* pInfo);

    /**
     * @brief Sets the hand from the batting data of the CPU player
     */
    void InitCpuBatHand();
    /**
     * @brief Sets the hand from the data of the CPU player
     */
    void InitCpuHand();
    /**
     * @brief Sets the team and the view of the player
     *
     * @param channel Remote channel, or a negative value for a CPU player
     */
    void SetTeam(int team, int channel);

    void SetModelMtx(const nw4r::math::VEC3& rScale,
                     const nw4r::math::MTX34& rMtx);
    void SetGround(const RPBsbKCol::Result& rResult);
    /**
     * @brief Advances the animation and poses the body
     */
    void CalcAnm(f32 step);

    /**
     * @brief Builds a head matrix that faces the look position
     *
     * @param rBase Head matrix from the animation, limits the angles
     */
    void CalcLookMtx(const nw4r::math::MTX34& rBase, nw4r::math::MTX34* pOut);
    void CalcLookRatio(f32 step);
    /**
     * @brief Gets the head matrix, turned to the look position
     */
    void GetHeadMtx(EGG::Matrix34f* pOut);
    void GetHeadMtx(const nw4r::math::MTX34& rBase, EGG::Matrix34f* pOut);

    void SetSide(int side);
    void SetCtrl(RPBsbCtrl* pCtrl);

    RPUtlVec3 GetPos();
    void SetPos(const RPUtlVec3& rPos);

    /**
     * @brief Turns one axis of a joint around for a left-handed player
     */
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
    BOOL mIsOfficial;                   // at 0x30
    BOOL mIsCpu;                        // at 0x34
    s32 mCpuID;                         // at 0x38
    int mCpuIndex;                      // at 0x3C
    RPUtlKokeshi* mpKokeshi;            // at 0x40
    RPSportsFaceChanger* mpFaceChanger; // at 0x44
    RPBsbModelAnm* mpModelAnm;          // at 0x48
    void* unk4C;                        // at 0x4C
    RPBsbCtrl* mpCtrl;                  // at 0x50
    RPBsbBall* mpBall;                  // at 0x54
    RPBsbField* unk58;                  // at 0x58
    RPBsbSound3DActor* mpSound3D;       // at 0x5C
    RPBsbSoundActor* mpSound;           // at 0x60
    RPBsbKCol::Result* mpGround;        // at 0x64, what the feet touch
    void* unk68;                        // at 0x68
    int mSide;                          // at 0x6C
    nw4r::math::VEC3 mOffset;           // at 0x70, from GetPos to mMtx
    EGG::Matrix34f mMtx;                // at 0x7C
    EGG::Matrix34f unkAC;               // at 0xAC
    RPUtlVec3 unkDC;                    // at 0xDC
    nw4r::math::VEC3 unkE8;             // at 0xE8
    bool unkF4;                         // at 0xF4
    u8 mIsLeftHanded;                   // at 0xF5
    bool unkF6;                         // at 0xF6
    u8 mViewNum;                        // at 0xF7
    int unkF8;                          // at 0xF8
    int unkFC;                          // at 0xFC
    int unk100;                         // at 0x100
    int mTeam;                          // at 0x104
    u32 mViewFlag;                      // at 0x108
    int unk10C;                         // at 0x10C
    int unk110;                         // at 0x110
    int unk114;                         // at 0x114
    f32 unk118;                         // at 0x118
    int unk11C;                         // at 0x11C
    f32 unk120;                         // at 0x120
    bool mIsLooking;                    // at 0x124
    f32 mLookRatio;                     // at 0x128, 1 = head faces mLookPos
    f32 unk12C;                         // at 0x12C
    f32 unk130;                         // at 0x130
    f32 unk134;                         // at 0x134
    f32 unk138;                         // at 0x138
    f32 unk13C;                         // at 0x13C
    f32 unk140;                         // at 0x140
    f32 unk144;                         // at 0x144
    RPUtlVec3 mLookPos;                 // at 0x148
    bool mIsFaceDirty;                  // at 0x154
    char UNK_0x158[0x164 - 0x158];
};

//! @}

#endif
