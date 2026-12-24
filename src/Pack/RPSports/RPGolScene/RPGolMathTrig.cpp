#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>

#include <nw4r/math.h>

/**
 * @brief Bends a value from 0 to 1 along a curve that keeps both ends
 * @details The result is x to the power of log2(1 / bias). A negative value gets
 * the result of its positive counterpart, with a minus sign.
 *
 * @param bias Result for x = 0.5. Above 0.5 the curve lies over the straight
 * line, below 0.5 it lies under it. 0 or less gives 0
 * @param x Value. Sizes under 0.001 give 0
 */
f32 RPGolMathTrig::Bias(f32 bias, f32 x) {
    f32 absX = x > 0.0f ? x : -x;
    if (absX < 0.001f) {
        return 0.0f;
    }

    if (bias <= 0.0f) {
        return 0.0f;
    }

    // 1.442695 is 1 / ln(2)
    f32 logX = nw4r::math::FLog(absX);
    f32 logBias = nw4r::math::FLog(1.0f / bias);
    f32 y = nw4r::math::FExp(1.442695f * (logBias * logX));
    if (x < 0.0f) {
        y = -y;
    }

    return y;
}

/**
 * @brief Finds the value that Bias turns into a result
 *
 * @param bias Bias of the curve, see Bias. For 0 or less the result is 1, for 1
 * or more it is 0
 * @param x Result of Bias. Sizes under 0.001 give 0
 */
f32 RPGolMathTrig::InvBias(f32 bias, f32 x) {
    f32 absX = x > 0.0f ? x : -x;
    if (absX < 0.001f) {
        return 0.0f;
    }

    if (bias <= 0.0f) {
        return 1.0f;
    }

    if (bias >= 1.0f) {
        return 0.0f;
    }

    // Power that Bias uses, log2(1 / bias)
    f32 exp = 1.442695f * nw4r::math::FLog(1.0f / bias);
    f32 y = nw4r::math::FExp(nw4r::math::FLog(absX) / exp);
    if (x < 0.0f) {
        y = -y;
    }

    return y;
}

/**
 * @brief Gets the arc cosine, in radians
 */
f32 RPGolMathTrig::Acos(f32 x) {
    return nw4r::math::Atan2Rad(nw4r::math::FSqrt(1.0f - x * x), x);
}
