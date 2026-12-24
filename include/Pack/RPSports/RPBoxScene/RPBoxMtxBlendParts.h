#ifndef RP_SPORTS_BOX_MTX_BLEND_PARTS_H
#define RP_SPORTS_BOX_MTX_BLEND_PARTS_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlend.h>
#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Blend of the body with three matrices
 * @details RPBoxBoxer::Body creates and resets it, but nothing reads the
 * members. Its purpose is unknown.
 */
class RPBoxMtxBlendHit : public RPBoxMtxBlend {
public:
    RPBoxMtxBlendHit();
    virtual ~RPBoxMtxBlendHit() {} // at 0x8

    virtual void LoadResource(); // at 0xC
    virtual void Reset();        // at 0x10

private:
    f32 unkC;                 // at 0xC
    s8 unk10;                 // at 0x10
    f32 unk14;                // at 0x14
    f32 unk18;                // at 0x18
    f32 unk1C;                // at 0x1C
    f32 unk20;                // at 0x20
    nw4r::math::MTX34 unk24;  // at 0x24
    nw4r::math::MTX34 unk54;  // at 0x54
    nw4r::math::MTX34 unk84;  // at 0x84
};

/**
 * @brief Blend that repeats, one for each arm
 * @details It has no effect: the ratio does not move and the matrix stays the
 * identity.
 */
class RPBoxMtxBlendLoop : public RPBoxMtxBlend {
public:
    RPBoxMtxBlendLoop();
    virtual ~RPBoxMtxBlendLoop() {} // at 0x8

    virtual void LoadResource(); // at 0xC
    virtual void Reset();        // at 0x10

    void CalcLoop(const RPBoxArm* pArm);

    const nw4r::math::MTX34& GetMtx() const {
        return mMtx;
    }

private:
    nw4r::math::MTX34 mMtx; // at 0xC
};

/**
 * @brief Turns a mitt of the trainer away while it is not held out
 * @details Only the arms of the trainer have it.
 */
class RPBoxMtxBlendArm : public RPBoxMtxBlend {
public:
    RPBoxMtxBlendArm();
    virtual ~RPBoxMtxBlendArm() {} // at 0x8

    virtual void LoadResource(); // at 0xC
    virtual void Reset();        // at 0x10

    void CalcArm(RPBoxArm* pArm);

    const nw4r::math::MTX34& GetMtx() const {
        return mMtx;
    }

private:
    nw4r::math::MTX34 mMtx; // at 0xC
};

//! @}

#endif
