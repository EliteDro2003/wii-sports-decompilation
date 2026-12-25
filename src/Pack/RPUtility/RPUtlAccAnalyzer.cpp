#include <Pack/RPUtility.h>

#include <egg/gfxe/eggDrawGX.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

const nw4r::math::VEC3 RPUtlAccAnalyzer::sRestAcc(0.0f, -1.0f, 0.0f);

namespace {

//! Debug colors (unused in retail)
const GXColor sDebugColors[] = {EGG::DrawGX::RED, EGG::DrawGX::GREEN,
                                EGG::DrawGX::BLUE, EGG::DrawGX::ORANGE};

//! Flag recorded alongside every new sample
#pragma explicit_zero_data on
u8 sDefaultFlag = 0;
#pragma explicit_zero_data reset

} // namespace

/**
 * @brief Constructor
 *
 * @param history Number of past samples to keep
 */
RPUtlAccAnalyzer::RPUtlAccAnalyzer(u32 history)
    : mpAccBuffer(NULL), mpDeltaBuffer(NULL), mpFlagBuffer(NULL) {
    mpAccBuffer = new RPUtlRingBuffer<nw4r::math::VEC3>(history);
    mpDeltaBuffer = new RPUtlRingBuffer<nw4r::math::VEC3>(history);
    mpFlagBuffer = new RPUtlRingBuffer<u8>(history);

    mAverageNum = 2;
    mDeltaRate = mAccRate = 0.2f;
}

/**
 * @brief Clears the history and the results
 * @details The averages and the average change become the acceleration at rest.
 * The length of the average becomes 0.
 */
void RPUtlAccAnalyzer::reset() {
    mpAccBuffer->clear();
    mpDeltaBuffer->clear();
    mpFlagBuffer->clear();

    mAverageAccDelta = sRestAcc;
    mAverageAcc = mAverageAccDelta;
    mPrevAverageAcc = sRestAcc;
    mAverageAccLen = 0.0f;

    onReset();
}

/**
 * @brief Hook for derived classes, called at the end of reset
 */
void RPUtlAccAnalyzer::onReset() {}

template <>
void RPUtlRingBuffer<nw4r::math::VEC3>::zero(nw4r::math::VEC3* pSample) {
    pSample->x = pSample->y = pSample->z = 0.0f;
}

/**
 * @brief Averages the newest samples per component
 *
 * @param[out] pAvg Average value
 * @param num Number of samples to average
 */
template <>
void RPUtlRingBuffer<nw4r::math::VEC3>::getAverage(nw4r::math::VEC3* pAvg,
                                                   u16 num) {
    zero(pAvg);

    for (int i = 0; i < num; i++) {
        const nw4r::math::VEC3* pSample = get(i);
        pAvg->x += pSample->x;
        pAvg->y += pSample->y;
        pAvg->z += pSample->z;
    }

    f32 scale = 1.0f / num;
    pAvg->x *= scale;
    pAvg->y *= scale;
    pAvg->z *= scale;
}

/**
 * @brief Updates the average acceleration, its change since the last call and
 * its length
 */
void RPUtlAccAnalyzer::calc() {
    mpAccBuffer->getAverage(&mAverageAcc, mAverageNum);

    nw4r::math::VEC3Sub(&mAverageAccDelta, &mAverageAcc, &mPrevAverageAcc);
    mPrevAverageAcc = mAverageAcc;

    mAverageAccLen = nw4r::math::VEC3Len(&mAverageAcc);
}

/**
 * @brief Smooths a new accelerometer sample and adds it to the history
 * @details The delta is the difference between the new sample and the last
 * smoothed acceleration, smoothed in the same way.
 *
 * @param x Acceleration X component
 * @param y Acceleration Y component
 * @param z Acceleration Z component
 */
void RPUtlAccAnalyzer::addSample(f32 x, f32 y, f32 z) {
    const nw4r::math::VEC3* pPrevAcc = mpAccBuffer->get(0);
    const nw4r::math::VEC3* pPrevDelta = mpDeltaBuffer->get(0);

    nw4r::math::VEC3 delta(x - pPrevAcc->x, y - pPrevAcc->y,
                           z - pPrevAcc->z);

    nw4r::math::VEC3 acc(pPrevAcc->x * (1.0f - mAccRate) + x * mAccRate,
                         pPrevAcc->y * (1.0f - mAccRate) + y * mAccRate,
                         pPrevAcc->z * (1.0f - mAccRate) + z * mAccRate);

    delta.x = pPrevDelta->x * (1.0f - mDeltaRate) + delta.x * mDeltaRate;
    delta.y = pPrevDelta->y * (1.0f - mDeltaRate) + delta.y * mDeltaRate;
    delta.z = pPrevDelta->z * (1.0f - mDeltaRate) + delta.z * mDeltaRate;

    mpDeltaBuffer->push(&delta);
    mpAccBuffer->push(&acc);
    mpFlagBuffer->push(&sDefaultFlag);
}
