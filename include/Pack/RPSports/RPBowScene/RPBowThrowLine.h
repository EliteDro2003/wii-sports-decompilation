#ifndef RP_SPORTS_BOW_THROW_LINE_H
#define RP_SPORTS_BOW_THROW_LINE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneObject.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The arrow and the dotted line on the lane that show where the player
 * aims
 * @details RPBowObjManager owns it and draws it. In a throw, the game modes set
 * the aim every frame with SetGuideAim from RPBowSequenceCommon.h. The arrow
 * lies at the start of the line, and its model shows whether the D-pad moves or
 * turns the player.
 */
class RPBowThrowLine : public RPBowSceneObject {
public:
    // total size: 0x6C
    virtual ~RPBowThrowLine();  // offset 0x0, size 0x4
    virtual void Update();      // at 0x14
    //! Arrow while the D-pad turns the player ("bwg_arrow_01")
    RPGrpModel* mpTurnArrow;          // offset 0x4, size 0x4
    //! Arrow while the D-pad moves the player ("bwg_arrow_00")
    RPGrpModel* mpMoveArrow;          // offset 0x8, size 0x4
    RPGrpModel* mpDotModels[16];      // offset 0xC, size 0x40
    //! 0 for the turn arrow, 1 for the move arrow
    u32 mActiveModelIndex;            // offset 0x4C, size 0x4
    u8 mIsVisible;                    // offset 0x50, size 0x1
    u8 pad51[3];                      // offset 0x51, size 0x3
    f32 mStartX;                      // offset 0x54, size 0x4
    f32 mAngle;                       // offset 0x58, size 0x4, in radians
    u8 mIsAimZoomed;                  // offset 0x5C, size 0x1 (not read)
    u8 pad5D[3];                      // offset 0x5D, size 0x3
    u32 field_0x60;                   // offset 0x60, size 0x4 (only set to 0)
    // The part of the lane that the dots may leave only near the player
    f32 mLimitCenter;                 // offset 0x64, size 0x4
    f32 mLimitWidth;                  // offset 0x68, size 0x4, to each side

    void SetArrowModels(RPGrpModel* pTurnArrow, RPGrpModel* pMoveArrow);
    void SetDotModel(u32 index, RPGrpModel* pDotModel);
    virtual void Reset();
    void Clear();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
};

//! @}

#endif
