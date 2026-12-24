#ifndef RP_SPORTS_BOW_PIN_MODEL_NAGITAOSHI_H
#define RP_SPORTS_BOW_PIN_MODEL_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>

//! @addtogroup rp_bow
//! @{

struct PinMatrixPair {
    // total size: 0x60
    nw4r::math::MTX34 realMtx;        // offset 0x0, size 0x30
    nw4r::math::MTX34 reflectionMtx;  // offset 0x30, size 0x30
};

/**
 * @brief The models of the 91 pins of the Power Throws training and of their
 * reflections in the floor
 * @details RPBowObjManager owns it. It works like RPBowPinModel, but does not
 * check whether a pin is in view, and casts no shadow.
 */
class RPBowPinModelNagitaoshi : public RPBowDebugObject,
                                public IRPGrpModelCallback {
public:
    virtual ~RPBowPinModelNagitaoshi();
    // Overrides IRPGrpModelCallback. Copies the pin matrices into the model.
    virtual void EditWorldMtx(RPGrpModel* pOther);

    RPGrpModel* mpModels[2];         // offset 0x8, size 0x8
    PinMatrixPair mMatrixPairs[91];  // offset 0x10, size 0x2220

    RPBowPinModelNagitaoshi();
    void setModels(RPGrpModel* pRealModel, RPGrpModel* pReflectionModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
    void transformMatrix(int pinIndex, const nw4r::math::MTX34* pMtx,
                         f32 yOffset);
    void clearMatrices(int startIndex);
};

//! @}

#endif
