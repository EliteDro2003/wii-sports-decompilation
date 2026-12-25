#ifndef RP_SPORTS_BOW_PIN_MODEL_H
#define RP_SPORTS_BOW_PIN_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneObject.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The models of up to ten pins and of their reflections in the floor
 * @details RPBowObjManager owns seven. Normally each has the pins of one lane,
 * but RPBowSequenceChallenge fills them one after the other with the pins of
 * many lanes. One model has all ten pins as joints. The matrices are set each
 * frame, and EditWorldMtx copies them to the joints.
 */
class RPBowPinModel : public RPBowSceneObject, public IRPGrpModelCallback {
public:
    // total size: 0x3D8
    virtual ~RPBowPinModel();

    RPGrpModel* mModels[2];               // offset 0x8, size 0x8
    nw4r::math::MTX34 mMatrices[10][2];   // offset 0x10, size 0x3C0
    RPGrpShadowTexture* mpShadowTexture;  // offset 0x3D0, size 0x4
    u32 mIndex;                           // offset 0x3D4, size 0x4, among the
                                          // seven, 0 casts a shadow

    void initializeModels(RPGrpModel* realModel, RPGrpModel* reflectionModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
    // Overrides IRPGrpModelCallback. Copies the pin matrices into the model.
    virtual void EditWorldMtx(RPGrpModel* pModel);
    void calculatePinTransforms(int index, f32 yOffset,
                                nw4r::math::MTX34* pClipper,
                                const nw4r::math::MTX34* pPinMtx,
                                nw4r::math::MTX34* pIsThrowView);
    void hideExcessPins(int count);
};

//! @}

#endif
