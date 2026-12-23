#ifndef RP_SPORTS_BSB_AVATAR_H
#define RP_SPORTS_BSB_AVATAR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbCtrl;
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
    RPBsbAvatar();
    virtual ~RPBsbAvatar(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void VF_0x28();      // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void VF_0x34();      // at 0x34
    /**
     * @brief Hides the models that are outside of the view
     */
    virtual void CalcView(); // at 0x38
    virtual void VF_0x3C();  // at 0x3C
    virtual void VF_0x40();  // at 0x40

    void SetSide(int side);
    void SetCtrl(RPBsbCtrl* pCtrl);
    void SetTeam(int team, int channel);
    /**
     * @brief Sets the hand from the data of the CPU player
     */
    void InitCpuHand();
    void InitCpuBatHand();
    /**
     * @brief Tests whether the Mii belongs to the player's own console
     */
    BOOL IsOfficial();
    void Draw();

    void SetMtx(const EGG::Matrix34f& rMtx) {
        mMtx = rMtx;
    }

public:
    int unk30;                             // at 0x30
    BOOL mIsCpu;                           // at 0x34
    s32 mCpuID;                            // at 0x38
    int mCpuIndex;                         // at 0x3C
    RPUtlKokeshi* mpKokeshi;               // at 0x40
    RPSportsFaceChanger* mpFaceChanger;    // at 0x44
    RPBsbModelAnm* mpModelAnm;             // at 0x48
    void* unk4C;                           // at 0x4C
    RPBsbCtrl* mpCtrl;                     // at 0x50
    RPBsbBall* mpBall;                     // at 0x54
    void* unk58;                           // at 0x58
    RPBsbSound3DActor* mpSound3D;          // at 0x5C
    RPBsbSoundActor* mpSound;              // at 0x60
    void* unk64;                           // at 0x64, size 0x18
    void* unk68;                           // at 0x68
    int mSide;                             // at 0x6C
    nw4r::math::VEC3 mOffset;              // at 0x70
    EGG::Matrix34f mMtx;                   // at 0x7C
    EGG::Matrix34f unkAC;                  // at 0xAC
    nw4r::math::VEC3 unkDC;                // at 0xDC
    nw4r::math::VEC3 unkE8;                // at 0xE8
    bool unkF4;                            // at 0xF4
    u8 mIsLeftHanded;                      // at 0xF5
    bool unkF6;                            // at 0xF6
    u8 unkF7;                              // at 0xF7
    int unkF8;                             // at 0xF8
    int unkFC;                             // at 0xFC
    int unk100;                            // at 0x100
    int mTeam;                             // at 0x104
    u32 mViewFlag;                         // at 0x108
    int unk10C;                            // at 0x10C
    int unk110;                            // at 0x110
    int unk114;                            // at 0x114
    f32 unk118;                            // at 0x118
    int unk11C;                            // at 0x11C
    f32 unk120;                            // at 0x120
    bool mIsLooking;                       // at 0x124
    f32 mLookRatio;                        // at 0x128
    f32 unk12C;                            // at 0x12C
    f32 unk130;                            // at 0x130
    f32 unk134;                            // at 0x134
    f32 unk138;                            // at 0x138
    f32 unk13C;                            // at 0x13C
    f32 unk140;                            // at 0x140
    f32 unk144;                            // at 0x144
    nw4r::math::VEC3 mLookPos;             // at 0x148
    bool mIsFaceChanged;                   // at 0x154
};

//! @}

#endif
