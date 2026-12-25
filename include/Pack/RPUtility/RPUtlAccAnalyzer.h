#ifndef RP_UTILITY_ACC_ANALYZER_H
#define RP_UTILITY_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this translation unit. Every class,
// function and member name below is a guess based on behavior.

/**
 * @brief Ring buffer of history samples
 * @details A sample is found by its age: 0 is the newest. The buffer holds
 * mSize samples, at most as many as were allocated.
 *
 * @tparam T Sample type
 */
template <typename T> class RPUtlRingBuffer {
private:
    u32 mCapacity; // at 0x0, allocated samples
    u32 mSize;     // at 0x4, samples in use
    T* mpBuffer;   // at 0x8
    u32 mHead;     // at 0xC, index of the newest sample

public:
    /**
     * @brief Constructor
     *
     * @param capacity Number of samples to allocate
     */
    RPUtlRingBuffer(u32 capacity);

    /**
     * @brief Destructor
     * @note The sample buffer is never freed
     */
    virtual ~RPUtlRingBuffer() {} // at 0x8

    /**
     * @brief Clears every sample and rewinds the buffer
     */
    virtual void clear(); // at 0xC

    /**
     * @brief Appends a new sample, overwriting the oldest one
     *
     * @param pSample New sample
     */
    virtual void push(const T* pSample) { // at 0x10
        mHead = (mHead + 1) % mSize;
        mpBuffer[mHead] = *pSample;
    }

    /**
     * @brief Overwrites a past sample
     *
     * @param pSample New sample value
     * @param age How many samples ago (0 = newest)
     */
    virtual void set(const T* pSample, u32 age); // at 0x14

    /**
     * @brief Averages the newest samples
     *
     * @param[out] pAvg Average value
     * @param num Number of samples to average
     */
    virtual void getAverage(T* pAvg, u16 num); // at 0x18

    /**
     * @brief Resets a sample to zero
     *
     * @param pSample Sample to reset
     */
    virtual void zero(T* pSample) { // at 0x1C
        *pSample = 0;
    }

    /**
     * @brief Accesses a past sample
     *
     * @param age How many samples ago (0 = newest)
     */
    virtual T* get(u32 age) { // at 0x20
        return &mpBuffer[getIndex(age)];
    }

    virtual u32 getCapacity() const { // at 0x24
        return mCapacity;
    }

    virtual void setSize(u32 size) { // at 0x28
        mSize = size;
    }
    virtual u32 getSize() const { // at 0x2C
        return mSize;
    }

    virtual u32 getHead() const { // at 0x30
        return mHead;
    }

private:
    /**
     * @brief Converts a sample age to a buffer index
     *
     * @param age How many samples ago (0 = newest)
     */
    u32 getIndex(u32 age) const {
        return mHead - age + (age > mHead ? mSize : 0);
    }
};

template <typename T>
RPUtlRingBuffer<T>::RPUtlRingBuffer(u32 capacity)
    : mCapacity(capacity), mSize(capacity), mpBuffer(NULL), mHead(0) {
    mpBuffer = new T[capacity];
}

template <typename T> void RPUtlRingBuffer<T>::clear() {
    for (u32 i = 0; i < mCapacity; i++) {
        zero(&mpBuffer[i]);
    }

    mHead = 0;
}

template <typename T>
void RPUtlRingBuffer<T>::set(const T* pSample, u32 age) {
    mpBuffer[getIndex(age)] = *pSample;
}

template <typename T> void RPUtlRingBuffer<T>::getAverage(T* pAvg, u16 num) {
    zero(pAvg);

    for (int i = 0; i < num; i++) {
        *pAvg += *get(i);
    }

    *pAvg = *pAvg / static_cast<f32>(num);
}

// Vector samples are summed and scaled component-wise
template <>
void RPUtlRingBuffer<nw4r::math::VEC3>::getAverage(nw4r::math::VEC3* pAvg,
                                                   u16 num);
template <>
void RPUtlRingBuffer<nw4r::math::VEC3>::zero(nw4r::math::VEC3* pSample);

/**
 * @brief Smooths the accelerometer samples of a Wii Remote and keeps a history
 * of them
 * @details Boxing derives its punch detection from it (RPBoxAccAnalyzer). The
 * owner calls addSample for every new sample of the remote and calc once per
 * frame. All values are in g.
 */
class RPUtlAccAnalyzer {
public:
    //! Acceleration of a Wii Remote at rest (also read by Boxing)
    static const nw4r::math::VEC3 sRestAcc;

protected:
    //! Number of the newest samples that calc averages
    u16 mAverageNum; // at 0x0
    //! Share of a new sample in the smoothed acceleration (0 to 1)
    f32 mAccRate; // at 0x4
    //! Share of a new delta in the smoothed acceleration delta (0 to 1)
    f32 mDeltaRate; // at 0x8

    //! Smoothed acceleration history
    RPUtlRingBuffer<nw4r::math::VEC3>* mpAccBuffer; // at 0xC
    //! Smoothed acceleration delta history
    RPUtlRingBuffer<nw4r::math::VEC3>* mpDeltaBuffer; // at 0x10
    //! One flag per sample. It starts as 0, Boxing stores its detection result
    RPUtlRingBuffer<u8>* mpFlagBuffer; // at 0x14

    //! Average acceleration (this frame)
    nw4r::math::VEC3 mAverageAcc; // at 0x18
    //! Average acceleration (last frame)
    nw4r::math::VEC3 mPrevAverageAcc; // at 0x24
    //! Change in average acceleration since last frame
    nw4r::math::VEC3 mAverageAccDelta; // at 0x30
    //! Magnitude of the average acceleration
    f32 mAverageAccLen; // at 0x3C

    // The vtable pointer follows the data members
public:
    RPUtlAccAnalyzer(u32 history);

    /**
     * @brief Destructor
     * @note The sample buffers are never freed
     */
    virtual ~RPUtlAccAnalyzer() {} // at 0x8

    virtual void reset(); // at 0xC
    virtual void calc(); // at 0x10
    virtual void onReset(); // at 0x14
    void addSample(f32 x, f32 y, f32 z);
};

//! @}

#endif
