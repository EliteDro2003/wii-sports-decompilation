#ifndef RP_SPORTS_BOW_GATE_H
#define RP_SPORTS_BOW_GATE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowModelPair.h>

//! @addtogroup rp_bow
//! @{

class RPBowGate : public RPBowDebugObject {
public:
    // total size: 0xB4
    virtual ~RPBowGate();     // offset 0x0, size 0x4
    RPGrpModelPair models[3];       // offset 0x4, size 0x18
    nw4r::math::MTX34 blurMtxs[3];  // offset 0x1C, size 0x90
    bool isActive;                  // offset 0xAC, size 0x1
    u8 pad1[3];                     // offset 0xAD, size 0x3
    f32 speed;                      // offset 0xB0, size 0x4

    virtual void Update();
    void setBlurModels(RPGrpModel* pReal1, RPGrpModel* pReal2, RPGrpModel* pReal3, RPGrpModel* pRefl1, RPGrpModel* pRefl2, RPGrpModel* pRefl3);
    virtual void Reset();
    void updateBlurTransform(const nw4r::math::MTX34* pBaseMtx, f32 speed);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
};

//! @}

#endif
