#ifndef RP_SPORTS_BSB_FIELDER_H
#define RP_SPORTS_BSB_FIELDER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFielderManager;
class RPBsbFielderSequence;
class RPSysEffect;

// NOTE: Only the names of RPBsbFielder and RPBsbFielderSequence are official
// (from the unit names). The rest are guesses.

/**
 * @brief Model that a fielder wears (glove, and the gear of the catcher)
 */
class RPBsbGlove : public RPUtlModelDebug {
public:
    RPBsbGlove();
    virtual ~RPBsbGlove(); // at 0x8

    virtual void Load(const char* pFileName, const char* pModelName,
                      const char* pAnmName); // at 0xC
    virtual void LoadAnm(const char* pFileName, const char* pModelName,
                         const char* pAnmName, int frame); // at 0x10
    virtual void Reset(); // at 0x14
    virtual void Calc();  // at 0x18
    virtual void Draw();  // at 0x1C

public:
    EGG::Matrix34f mMtx; // at 0x8
};

/**
 * @brief Creates an effect after a few frames
 */
class RPBsbDelayedEffect : public RPUtlObject {
public:
    explicit RPBsbDelayedEffect(RPSysEffect* pEffect);
    virtual ~RPBsbDelayedEffect(); // at 0x8

    virtual BOOL VF_0x18(); // at 0x18

public:
    int mStep;             // at 0x14
    f32 mTimer;            // at 0x18
    RPSysEffect* mpEffect; // at 0x1C
};

/**
 * @brief Fielder. The pitcher is a fielder too.
 */
class RPBsbFielder : public RPBsbAvatar {
public:
    RPBsbFielder();
    virtual ~RPBsbFielder(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void CalcFace();     // at 0x34
    virtual void VF_0x3C();      // at 0x3C
    virtual void VF_0x40();      // at 0x40

    // The functions from 0x44 to 0x60 ask or change the state of mpSequence
    virtual void VF_0x44();         // at 0x44
    virtual void VF_0x48();         // at 0x48
    virtual bool VF_0x4C();         // at 0x4C
    virtual bool VF_0x50();         // at 0x50
    virtual bool VF_0x54();         // at 0x54
    virtual bool VF_0x58();         // at 0x58
    virtual bool VF_0x5C();         // at 0x5C
    virtual bool VF_0x60();         // at 0x60
    /**
     * @brief Moves the glove to the hand
     */
    virtual void CalcGloveMtx(f32); // at 0x64
    /**
     * @brief Moves the ball that the player holds
     */
    virtual void CalcHeldBall(f32); // at 0x68

    /**
     * @brief Creates the Mii
     */
    void CreateKokeshi(const RPSysKokeshiGenInfo& rInfo);
    /**
     * @brief Loads the glove and the gear
     */
    void LoadGlove();
    /**
     * @brief Updates the model of the glove
     */
    void CalcGlove();

    // TODO: The other functions are not declared yet.

public:
    RPUtlVec3 unk164;                 // at 0x164, a velocity
    RPUtlVec3 unk170;                 // at 0x170, an acceleration
    RPUtlVec3 unk17C;                 // at 0x17C, the last position
    RPUtlVec3 unk188;                 // at 0x188
    f32 unk194;                       // at 0x194
    f32 unk198;                       // at 0x198
    f32 unk19C;                       // at 0x19C
    f32 unk1A0;                       // at 0x1A0
    f32 unk1A4;                       // at 0x1A4
    f32 unk1A8;                       // at 0x1A8
    f32 unk1AC;                       // at 0x1AC
    f32 unk1B0;                       // at 0x1B0
    f32 unk1B4;                       // at 0x1B4
    RPUtlVec3 mHomePos;               // at 0x1B8
    RPUtlVec3 unk1C4;                 // at 0x1C4, the shadow position
    RPUtlVec3 unk1D0;                 // at 0x1D0
    EGG::Matrix34f mHeadMtx;          // at 0x1DC
    char UNK_0x20C[0x218 - 0x20C];
    RPUtlVec3 unk218;                 // at 0x218
    f32 unk224;                       // at 0x224
    f32 unk228;                       // at 0x228
    f32 unk22C;                       // at 0x22C
    RPBsbFielderSequence* mpSequence; // at 0x230
    RPBsbFielderManager* mpManager;   // at 0x234
    RPSysEffect* unk238;              // at 0x238
    RPSysEffect* unk23C;              // at 0x23C
    RPSysEffect* mpShockEffect;       // at 0x240
    void* unk244;                     // at 0x244
    bool unk248;                      // at 0x248
    int unk24C;                       // at 0x24C
    RPBsbDelayedEffect* mpDelayedShock; // at 0x250
    void* unk254;                     // at 0x254
    RPBsbGlove* mpGlove;              // at 0x258
    EGG::Matrix34f mGloveMtx;         // at 0x25C
    RPBsbGlove* mpMask;               // at 0x28C, only for the catcher
    RPBsbGlove* mpProtector;          // at 0x290, only for the catcher
    EGG::Matrix34f unk294[6];         // at 0x294
    RPUtlVec3 unk3B4;                 // at 0x3B4
    RPUtlVec3 unk3C0;                 // at 0x3C0
    RPUtlVec3 unk3CC;                 // at 0x3CC
    char UNK_0x3D8[0x3E0 - 0x3D8];
    bool unk3E0;                      // at 0x3E0
    bool unk3E1;                      // at 0x3E1
    f32 unk3E4;                       // at 0x3E4
    f32 unk3E8;                       // at 0x3E8
    char UNK_0x3EC[0x3F0 - 0x3EC];
    int unk3F0;                       // at 0x3F0
    int unk3F4;                       // at 0x3F4
    f32 unk3F8;                       // at 0x3F8
    bool unk3FC;                      // at 0x3FC
    bool unk3FD;                      // at 0x3FD
    bool unk3FE;                      // at 0x3FE
    bool unk3FF;                      // at 0x3FF
    int unk400;                       // at 0x400
    int unk404;                       // at 0x404
    bool unk408;                      // at 0x408
    bool unk409;                      // at 0x409
    int unk40C;                       // at 0x40C
    int unk410;                       // at 0x410
};

//! @}

#endif
