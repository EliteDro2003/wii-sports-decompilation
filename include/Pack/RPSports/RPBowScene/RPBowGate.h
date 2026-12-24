#ifndef RP_SPORTS_BOW_GATE_H
#define RP_SPORTS_BOW_GATE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowModelPair.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief A gate that stands on the lane in Spin Control
 * @details It has a left post, a bar and a right post, each with a mirrored
 * model for the reflection in the lane. RPBowObjManager makes the gates, and
 * RPBowSequenceChallenge places them on the obstacles of the lanes in view.
 */
class RPBowGate : public RPBowDebugObject {
public:
    // total size: 0xB4
    virtual ~RPBowGate(); // offset 0x0, size 0x4

    //! [0] left post, [1] bar, [2] right post
    RPGrpModelPair models[3];  // offset 0x4, size 0x18
    nw4r::math::MTX34 mtxs[3]; // offset 0x1C, size 0x90, same order as models
    bool isVisible;            // offset 0xAC, size 0x1
    u8 pad1[3];                // offset 0xAD, size 0x3
    f32 halfWidth;             // offset 0xB0, size 0x4, center to each post

    virtual void Update();
    void SetModels(RPGrpModel* pLeftPost, RPGrpModel* pBar,
                   RPGrpModel* pRightPost, RPGrpModel* pLeftPostRefl,
                   RPGrpModel* pBarRefl, RPGrpModel* pRightPostRefl);
    virtual void Reset();
    void SetTransform(const nw4r::math::MTX34* pBaseMtx, f32 newHalfWidth);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
};

//! @}

#endif
