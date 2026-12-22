#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>

#include <nw4r/math.h>

f32 RPGolMathTrig::fn_802A3CF4(f32 a, f32 b) {
    f32 x = b > 0.0f ? b : -b;
    if (x < 0.001f) {
        return 0.0f;
    }

    if (a <= 0.0f) {
        return 0.0f;
    }

    // 1.442695 is 1 / ln(2)
    f32 logX = nw4r::math::FLog(x);
    f32 logA = nw4r::math::FLog(1.0f / a);
    f32 y = nw4r::math::FExp(1.442695f * (logA * logX));
    if (b < 0.0f) {
        y = -y;
    }

    return y;
}

f32 RPGolMathTrig::fn_802A3BF4(f32 a, f32 b) {
    f32 x = b > 0.0f ? b : -b;
    if (x < 0.001f) {
        return 0.0f;
    }

    if (a <= 0.0f) {
        return 1.0f;
    }

    if (a >= 1.0f) {
        return 0.0f;
    }

    f32 exp = 1.442695f * nw4r::math::FLog(1.0f / a);
    f32 y = nw4r::math::FExp(nw4r::math::FLog(x) / exp);
    if (b < 0.0f) {
        y = -y;
    }

    return y;
}

f32 RPGolMathTrig::Acos(f32 x) {
    return nw4r::math::Atan2Rad(nw4r::math::FSqrt(1.0f - x * x), x);
}
