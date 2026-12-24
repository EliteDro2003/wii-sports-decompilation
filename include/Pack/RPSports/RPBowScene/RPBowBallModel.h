#ifndef RP_SPORTS_BOW_BALL_MODEL_H
#define RP_SPORTS_BOW_BALL_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowModelPair.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Draws the ball of one lane, with its reflection and shadow
 * @details RPBowObjManager owns seven, one for each lane. Ball 0 belongs to the
 * lane of the player and is the only one with a shadow. RPBowLaneManager or the
 * sequence sets the place every frame. The sequence sets the kind and the
 * opacity of ball 0, and RPBowNPC sets the kind of the others.
 */
class RPBowBallModel : public RPBowDebugObject {
public:
    // total size: 0x88
    virtual ~RPBowBallModel();          // offset 0x0, size 0x4

    // The kinds of ball: four colors of the normal ball, then four of the ball
    // for pros
    RPGrpModelPair models[8];            // offset 0x4, size 0x40
    nw4r::math::MTX34 mtx;               // offset 0x44, size 0x30
    f32 radius;                          // offset 0x74, size 0x4, not read
    u32 index;                           // offset 0x78, size 0x4, kind of ball
    f32 alpha;                           // offset 0x7C, size 0x4
    RPGrpShadowTexture* pShadowTexture;  // offset 0x80, size 0x4
    BOOL disableShadow;                  // offset 0x84, size 0x4

    void Init();
    void setModelSet(u32 index, RPGrpModel* realModel,
                     RPGrpModel* reflectionModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

//! @}

#endif
