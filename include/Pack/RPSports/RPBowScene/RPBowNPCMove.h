#ifndef RP_SPORTS_BOW_NPCMOVE_H
#define RP_SPORTS_BOW_NPCMOVE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The paths of a player on one of the other lanes
 * @details Each RPBowNPCPlayer owns one and asks it for the position in each
 * frame of a walk. The paths are straight lines between the seat, the ball
 * return and the approach area of the lane.
 *
 * The functions calculate relative to the lane and return a position in the
 * scene.
 */
class RPBowNPCMove : public IRPSysHostIOSocket {
public:
    // total size: 0x1C
    virtual ~RPBowNPCMove();

    s32 laneIdx;                     // offset 0x4, size 0x4 (from 0)
    s32 npcIdx;                      // offset 0x8, size 0x4 (from 0 to 2)
    //! Whether the last position was the end of the path
    u8 isMovementComplete;           // offset 0xC, size 0x1
    u8 pad0D[3];                     // offset 0xD, size 0x3
    //! Start of CalcReturnPos and CalcWalkPos, relative to the lane
    nw4r::math::VEC3 returnStartPos; // offset 0x10, size 0xC

    void fn_80346568();
    nw4r::math::VEC3 CalcReturnPos(f32 frame);
    nw4r::math::VEC3 CalcWalkPos(f32 frame, f32 ballZ, bool* pIsHoldingBall);
    nw4r::math::VEC3 CalcWalkOutPos(f32 frame, f32 ballZ, bool* pIsHoldingBall,
                                    f32* pRatio);
    nw4r::math::VEC3 calculateLaneSeatCenter() const;
    void initNpcMovementState(int laneIdx, int npcIdx);
    void setNpcReturnStartPos(nw4r::math::VEC3 pos);

private:
    inline nw4r::math::VEC3 getSeatPos() const;
    inline nw4r::math::VEC3 getBallReturnPos() const;
};

//! @}

#endif
