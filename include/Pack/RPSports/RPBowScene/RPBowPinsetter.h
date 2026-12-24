#ifndef RP_SPORTS_BOW_PINSETTER_H
#define RP_SPORTS_BOW_PINSETTER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The model of the machine that sweeps and sets the pins of one lane
 * @details RPBowObjManager owns seven of them, one per lane. This class only
 * plays the animation. RPBowLane::UpdatePinSetter decides which part of it
 * comes next and moves the pins to match.
 */
class RPBowPinsetter : public RPBowDebugObject {
public:
    // total size: 0x4C

    /**
     * @brief Parts of the animation, see stageRanges in Draw
     */
    enum EStage {
        EStage_Rest,       //!< Stands still, mostly hidden (see Draw)
        EStage_BallPassed, //!< The ball has passed the pins
        EStage_LiftPins,   //!< Picks up the standing pins
        EStage_Sweep,      //!< Sweeps the lane and puts the pins down
        EStage_Max
    };

    virtual ~RPBowPinsetter();

    RPGrpModel* mpModel[2];  // offset 0x4, size 0x8 (model, reflection)
    nw4r::math::MTX34 mMtx;  // offset 0xC, size 0x30
    int mStage;              // offset 0x3C, size 0x4 (EStage)
    int mNextStage;          // offset 0x40, size 0x4 (EStage, starts when the
                             // current one has ended)
    float mAngle;            // offset 0x44, size 0x4 (set to -175, not read)
    float mFrame;            // offset 0x48, size 0x4 (of the animation)

    void SetModels(RPGrpModel* pModel, RPGrpModel* pReflection);
    virtual void Reset();
    void SetPos(f32 x, f32 z);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

//! @}

#endif
