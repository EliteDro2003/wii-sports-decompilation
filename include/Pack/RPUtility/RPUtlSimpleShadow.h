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
 * @brief Textured quad drawn under an object as a blob shadow
 */
class RPUtlSimpleShadow {
public:
    RPUtlSimpleShadow();

    /**
     * @brief Sets the shadow texture and records its size
     *
     * @param pTexture Shadow texture
     */
    void SetTexture(const EGG::ResTIMG* pTexture);

    /**
     * @brief Resets the recorded texture size
     */
    void ClearSize();

    /**
     * @brief Draws the shadow as a translucent textured quad
     *
     * @param rPos Shadow position
     * @param rDir Shadow orientation
     * @param alpha Shadow opacity (0-255)
     * @param size Width and height of the quad
     */
    void Draw(const nw4r::math::VEC3& rPos, const RPUtlDir& rDir, f32 alpha,
              f32 size);

    /**
     * @brief Gets the view matrix of the current camera
     */
    static const nw4r::math::MTX34& GetViewMtx() DECOMP_DONT_INLINE;

private:
    const EGG::ResTIMG* mpTexture; // at 0x0
    f32 mWidth;                    // at 0x4
    f32 mHeight;                   // at 0x8
};

//! @}

#endif
