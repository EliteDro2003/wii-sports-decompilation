#ifndef RP_UTILITY_STABLE_VALUE_H
#define RP_UTILITY_STABLE_VALUE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Every name is a guess. The
// two functions keep their placeholder names in the unit RPUtlStableValue.

class RPUtlStableValue;

extern "C" {

void fn_801C739C(RPUtlStableValue* pValue);
void fn_801C734C(RPUtlStableValue* pValue, const f32* pTarget, f32 threshold,
                 f32 nearRate, f32 farRate);

}

/**
 * @brief Value that follows a target
 * @details Also counts how many frames in a row it stayed close to the target.
 */
class RPUtlStableValue {
private:
    f32 mValue; // at 0x0
    u16 mCount; // at 0x4

public:
    virtual ~RPUtlStableValue() {} // at 0x8

    void Reset() {
        fn_801C739C(this);
    }

    /**
     * @brief Moves the value towards a target
     *
     * @param rTarget Target
     * @param rThreshold Distance below which the value counts as close
     * @param nearRate Part of the distance to move when close
     * @param farRate Part of the distance to move otherwise
     */
    void Calc(const f32& rTarget, const f32& rThreshold, f32 nearRate,
              f32 farRate) {
        fn_801C734C(this, &rTarget, rThreshold, nearRate, farRate);
    }

    const f32& GetValue() const {
        return mValue;
    }
};

//! @}

#endif
