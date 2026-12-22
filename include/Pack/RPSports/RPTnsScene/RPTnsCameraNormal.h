#ifndef RP_SPORTS_TNS_CAMERA_NORMAL_H
#define RP_SPORTS_TNS_CAMERA_NORMAL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPUtlViewClipper;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera behind the players that keeps them and the ball in the view
 */
class RPTnsCameraNormal : public RPTnsCameraBase {
public:
    /**
     * @brief Ways to change from the previous camera to this one
     */
    enum EBlend {
        EBlend_None,
        EBlend_Linear,
        EBlend_Direct, // curve, where both cameras look 350 units ahead
        EBlend_Target, // curve, where both cameras look at their target
    };

    enum EFlag {
        EFlag_FollowBall = 1 << 0,
        EFlag_ServeView = 1 << 1,
        EFlag_UpdateBall = 1 << 2,
    };

public:
    RPTnsCameraNormal();

    virtual void OnReset();    // at 0xC
    virtual void Calc();       // at 0x10
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C
    virtual void GetView(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                         f32* pFovy); // at 0x20

private:
    /**
     * @brief Finds the closest view that shows the players and the ball
     */
    void CalcGoal(nw4r::math::VEC3* pPos, RPUtlDir* pDir);

    void GetViewLinear(nw4r::math::VEC3* pPos, RPUtlDir* pDir, f32* pFovy);
    void GetViewDirect(nw4r::math::VEC3* pPos, RPUtlDir* pDir, f32* pFovy);
    void GetViewTarget(nw4r::math::VEC3* pPos, RPUtlDir* pDir, f32* pFovy);

public:
    RPUtlViewClipper* mpViewClipper; // at 0x60
    f32 mBlend;       // at 0x64, 0 for the previous camera, 1 for this one
    f32 mBlendSpeed;  // at 0x68
    f32 mBlendTarget; // at 0x6C
    int mBlendType;   // at 0x70, see EBlend
    u32 mFlags;       // at 0x74, see EFlag
    f32 mServeRate;   // at 0x78, 1 for the serve view
    nw4r::math::VEC3 mBallPos; // at 0x7C, where the ball will be soon
    f32 mBallVelocityZ;        // at 0x88, in the last frame
    f32 mBallRate;             // at 0x8C, grows until the ball turns around
    f32 mBallSpeedRate;        // at 0x90
};

//! @}

#endif
