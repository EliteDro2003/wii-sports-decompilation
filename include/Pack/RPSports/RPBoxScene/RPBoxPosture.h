#ifndef RP_SPORTS_BOX_POSTURE_H
#define RP_SPORTS_BOX_POSTURE_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. This header has what RPBoxBoxer needs.

/**
 * @brief Posture of the whole body
 */
class RPBoxPosture {
public:
    RPBoxPosture(RPBoxBoxer* pBoxer);

    /**
     * @brief Pushes the boxer away from the ropes (guess)
     */
    void Push(const RPBoxBoxer* pBoxer, const nw4r::math::VEC3* pPush);

    void SetBlendRatio(f32 ratio) {
        mBlendRatio = ratio;
    }

public:
    char unk0[0x4];
    nw4r::math::MTX34 unk4;   // at 0x4
    nw4r::math::MTX34 unk34;  // at 0x34
    char unk64[0x134 - 0x64];
    f32 mBlendRatio;          // at 0x134
    char unk138[0x170 - 0x138];
    int unk170;               // at 0x170
    char unk174[0x20C - 0x174];
    nw4r::math::VEC3 unk20C;  // at 0x20C
    char unk218[0x278 - 0x218];
};

// TODO: Make these members (RPBoxCameraNormal calls them)
extern "C" {

/**
 * @brief Gets the matrix of the head (guess)
 */
void fn_80302A34(const RPBoxPosture* pPosture, nw4r::math::MTX34* pMtx);
/**
 * @brief Gets the height of the head, always the same (guess)
 */
f32 fn_80302A2C(const RPBoxPosture* pPosture);

}

//! @}

#endif
