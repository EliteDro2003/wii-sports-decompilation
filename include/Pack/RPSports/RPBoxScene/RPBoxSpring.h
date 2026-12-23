#ifndef RP_SPORTS_BOX_SPRING_H
#define RP_SPORTS_BOX_SPRING_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPUtlRigid;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Spring between two rigid bodies
 */
class RPBoxSpring {
private:
    RPUtlRigid* mpRigids[2];         // at 0x0
    nw4r::math::VEC3 mOffsets[2];    // at 0x8, ends, in body space
    nw4r::math::VEC3 mPositions[2];  // at 0x20, ends, in world space
    nw4r::math::VEC3 mLastPositions[2]; // at 0x38
    f32 mLength;                     // at 0x50
    f32 mRestLength;                 // at 0x54
    f32 mRates[2];                   // at 0x58, how much each body moves

    // The vtable pointer follows the data members, at 0x60

public:
    RPBoxSpring(RPUtlRigid* pRigid0, RPUtlRigid* pRigid1);
    virtual ~RPBoxSpring() {} // at 0x8

    void Reset();

    /**
     * @brief Pulls or pushes the two bodies
     *
     * @param pull Strength when longer than the rest length
     * @param pullDamp Damping when longer than the rest length
     * @param push Strength when shorter than the rest length
     * @param pushDamp Damping when shorter than the rest length
     * @param angRate Scale of the turn
     * @param linRate Scale of the push
     */
    void Calc(f32 pull, f32 pullDamp, f32 push, f32 pushDamp, f32 angRate,
              f32 linRate);

    void SetRate(int i, f32 rate) {
        mRates[i] = rate;
    }
    void SetRestLength(f32 length) {
        mRestLength = length;
    }
    void SetOffset(int i, const nw4r::math::VEC3& rOffset) {
        mOffsets[i].x = rOffset.x;
        mOffsets[i].y = rOffset.y;
        mOffsets[i].z = rOffset.z;
    }
    const nw4r::math::VEC3& GetPosition(int i) const {
        return mPositions[i];
    }
    f32 GetLength() const {
        return mLength;
    }
    f32 GetRestLength() const {
        return mRestLength;
    }
    void SetOffsets(const nw4r::math::VEC3& rOffset0,
                    const nw4r::math::VEC3& rOffset1) {
        mOffsets[0].x = rOffset0.x;
        mOffsets[0].y = rOffset0.y;
        mOffsets[0].z = rOffset0.z;
        mOffsets[1].x = rOffset1.x;
        mOffsets[1].y = rOffset1.y;
        mOffsets[1].z = rOffset1.z;
    }
};

//! @}

#endif
