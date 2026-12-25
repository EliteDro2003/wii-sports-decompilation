#ifndef RP_UTILITY_SIMPLE_SHADOW_H
#define RP_UTILITY_SIMPLE_SHADOW_H
#include <Pack/types_pack.h>

#include <egg/gfx.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPUtlDir;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Flat shadow: a square with a texture
 * @details The ball of Tennis uses it. The training wall only calls GetViewMtx.
 */
class RPUtlSimpleShadow {
public:
    RPUtlSimpleShadow();

    void SetTexture(const EGG::ResTIMG* pTexture);

    void ClearSize();

    void Draw(const nw4r::math::VEC3& rPos, const RPUtlDir& rDir, f32 alpha,
              f32 size);

    static const nw4r::math::MTX34& GetViewMtx() DECOMP_DONT_INLINE;

private:
    const EGG::ResTIMG* mpTexture; // at 0x0
    f32 mWidth;                    // at 0x4
    f32 mHeight;                   // at 0x8
};

//! @}

#endif
