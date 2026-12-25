#ifndef RP_UTILITY_STABLE_VALUE_H
#define RP_UTILITY_STABLE_VALUE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Every name is a guess.

// Forward declarations
class RPUtlStableValue;

extern "C" {

void RPUtlStableValueReset(RPUtlStableValue* pValue);
void RPUtlStableValueCalc(RPUtlStableValue* pValue, const f32* pTarget,
                          f32 threshold, f32 nearRate, f32 farRate);

}

/**
 * @brief Value that follows a target smoothly
 * @details The camera of Boxing uses it. The functions are in
 * RPUtlStableValue.cpp.
 */
class RPUtlStableValue {
private:
    f32 mValue; // at 0x0
    u16 mCount; // at 0x4, frames in a row close to the target, never read

public:
    virtual ~RPUtlStableValue() {} // at 0x8

    void Reset() {
        RPUtlStableValueReset(this);
    }

    void Calc(const f32& rTarget, const f32& rThreshold, f32 nearRate,
              f32 farRate) {
        RPUtlStableValueCalc(this, &rTarget, rThreshold, nearRate, farRate);
    }

    const f32& GetValue() const {
        return mValue;
    }
};

//! @}

#endif
