#ifndef RP_SPORTS_TNS_BALL_H
#define RP_SPORTS_TNS_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlModel.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallManager;
class RPTnsBallPredict;
class RPTnsPlayer;
class RPUtlSimpleShadow;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis ball
 */
class RPTnsBall : public RPUtlModel {
public:
    RPTnsBall();
    virtual ~RPTnsBall(); // at 0x8

    /**
     * @brief Stops the ball
     */
    void fn_80222B04();
    /**
     * @brief Predicts the ball after a number of steps
     */
    void fn_802233D8(int step, nw4r::math::VEC3* pPos, nw4r::math::VEC3* pVel);

public:
    char unk44[0x1B0 - 0x44];
    BOOL mIsActive;             // at 0x1B0
    void* mpSoundObject;        // at 0x1B4
    nw4r::math::VEC3 mVelocity; // at 0x1B8
    int unk1C4;                 // at 0x1C4
    u32 mFlags;                 // at 0x1C8
    int mBounceNum;             // at 0x1CC
    char unk1D0[0x1D4 - 0x1D0];
    RPUtlSimpleShadow* mpShadow; // at 0x1D4
    f32 unk1D8;                  // at 0x1D8
    RPTnsPlayer* mpPlayer;       // at 0x1DC, last player that hit the ball
    RPTnsBallPredict* mpPredict; // at 0x1E0
    u32 unk1E4;                  // at 0x1E4
    u32 unk1E8;                  // at 0x1E8
    int unk1EC;                  // at 0x1EC
    void* unk1F0;                // at 0x1F0
    u8 unk1F4;                   // at 0x1F4
    char unk1F5[0x208 - 0x1F5];
    RPTnsBallManager* mpManager; // at 0x208
    char unk20C[0x26C - 0x20C];
    void* unk26C; // at 0x26C
    void* unk270; // at 0x270
};

//! @}

#endif
