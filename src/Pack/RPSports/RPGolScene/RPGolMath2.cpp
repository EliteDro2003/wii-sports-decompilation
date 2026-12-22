#include <Pack/RPSports/RPGolScene/RPGolMath2.h>

// TODO: The original also has 0x88 bytes of .bss after these, which nothing
// uses, and its 1.0f comes before its 0.0f in .sdata2. The code is the same.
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
