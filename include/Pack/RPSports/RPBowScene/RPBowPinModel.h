#ifndef RP_SPORTS_BOW_PIN_MODEL_H
#define RP_SPORTS_BOW_PIN_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>

//! @addtogroup rp_bow
//! @{

class RPBowPinModel : public RPBowDebugObject, public IRPGrpModelCallback {
public:
    // total size: 0x3D8
    virtual ~RPBowPinModel();

    RPGrpModel* mModels[2];               // offset 0x8, size 0x8
    nw4r::math::MTX34 mMatrices[10][2];   // offset 0x10, size 0x3C0
    RPGrpShadowTexture* mpShadowTexture;  // offset 0x3D0, size 0x4
    u32 mUseShadows;                      // offset 0x3D4, size 0x4

    void initializeModels(RPGrpModel* realModel, RPGrpModel* reflectionModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
    // Overrides IRPGrpModelCallback. Copies the pin matrices into the model.
    virtual void EditWorldMtx(RPGrpModel* pModel);
    void calculatePinTransforms(int index, f32 yOffset, nw4r::math::MTX34* pMtxA, const nw4r::math::MTX34* pMtxB, nw4r::math::MTX34* pMtxC);
    void hideExcessPins(int count);
};

//! @}

#endif
