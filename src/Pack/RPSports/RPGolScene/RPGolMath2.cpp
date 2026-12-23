#include <Pack/RPSports/RPGolScene/RPGolMath2.h>

const nw4r::math::VEC3 RPGolMath2::VEC3_ZERO(0.0f, 0.0f, 0.0f);
const nw4r::math::VEC3 RPGolMath2::VEC3_X(1.0f, 0.0f, 0.0f);
const nw4r::math::VEC3 RPGolMath2::VEC3_Y(0.0f, 1.0f, 0.0f);
const nw4r::math::VEC3 RPGolMath2::VEC3_Z(0.0f, 0.0f, 1.0f);
const nw4r::math::VEC3 RPGolMath2::VEC3_ONE(1.0f, 1.0f, 1.0f);
const nw4r::math::VEC2 RPGolMath2::VEC2_ZERO(0.0f, 0.0f);
const RPUtlDir RPGolMath2::DIR_IDENTITY = {VEC3_X, VEC3_Y, VEC3_Z};
const nw4r::math::MTX34 RPGolMath2::MTX34_IDENTITY(1.0f, 0.0f, 0.0f, 0.0f,
                                                   0.0f, 1.0f, 0.0f, 0.0f,
                                                   0.0f, 0.0f, 1.0f, 0.0f);

// NOTE: The original has 0x88 bytes here that no code uses, like RPGolSwing.cpp.
// The type is a guess.
static f32 sUnused[2][17];

/**
 * @brief Gets the part of a rate that is left
 *
 * NOTE: The original has 1.0f in front of 0.0f in .sdata2. This shows that the
 * linker removed a function which nothing calls. The name and the body are
 * guesses.
 */
f32 RPGolMath2Stripped(f32 rate) {
    return 1.0f - rate;
}
