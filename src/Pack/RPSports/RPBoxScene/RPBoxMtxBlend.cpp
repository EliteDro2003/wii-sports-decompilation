#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlend.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

/**
 * @brief Moves the ratio
 *
 * @param step Change per game frame
 */
void RPBoxMtxBlend::Calc(f32 step) {
    mRatio += step * RP_DEBUG_STUB_7::GetFrameStep();

    switch (mMode) {
    case EMode_Clamp: {
        if (mRatio > 1.0f) {
            mRatio = 1.0f;
        } else if (mRatio < 0.0f) {
            mRatio = 0.0f;
        }
        break;
    }

    case EMode_Loop: {
        while (mRatio > 1.0f) {
            mRatio -= 1.0f;
        }
        while (mRatio < 0.0f) {
            mRatio += 1.0f;
        }
        break;
    }
    }
}

void RPBoxMtxBlend::Reset() {
    mRatio = 0.0f;
}

void RPBoxMtxBlend::LoadResource() {}

RPBoxMtxBlend::RPBoxMtxBlend(EMode mode) {
    mMode = mode;
}
