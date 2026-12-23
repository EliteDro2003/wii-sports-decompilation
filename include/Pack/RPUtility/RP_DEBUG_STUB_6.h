#ifndef RP_UTILITY_DEBUG_STUB_6_H
#define RP_UTILITY_DEBUG_STUB_6_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are placeholders.

/**
 * @brief Release-stubbed debug object kept in two intrusive lists
 * @details Every instance joins a list of all objects when constructed.
 * Activated objects also join a list that ClearActive empties. The Boxing
 * scene uses it. The hooks are all inline and empty.
 */
class RP_DEBUG_STUB_6 : public RP_DEBUG_STUB_1 {
    friend class RP_DEBUG_STUB_7;

public:
    /**
     * @brief Empties the active list
     */
    static void ClearActive();

    RP_DEBUG_STUB_6();
    virtual ~RP_DEBUG_STUB_6() {} // at 0x8

    virtual void VF_0xC() {}  // at 0xC
    virtual void VF_0x10() {} // at 0x10
    virtual void VF_0x14() {} // at 0x14
    virtual void VF_0x18() {} // at 0x18
    virtual void VF_0x1C() {} // at 0x1C
    virtual void VF_0x20() {} // at 0x20
    virtual void VF_0x24() {} // at 0x24

    /**
     * @brief Appends this object to the active list
     */
    void Activate();

    /**
     * @brief Tests whether this object is in the active list
     */
    bool IsActive() const {
        return mFlags & FLAG_ACTIVE;
    }

private:
    enum {
        FLAG_ACTIVE = 1 << 0,
    };

    RP_DEBUG_STUB_6* mpNextActive; // at 0x4
    RP_DEBUG_STUB_6* mpNext;       // at 0x8
    u16 mFlags;                    // at 0xC

    static RP_DEBUG_STUB_6* spActiveHead;
    static RP_DEBUG_STUB_6* spActiveTail;
    static RP_DEBUG_STUB_6* spHead;
    static RP_DEBUG_STUB_6* spTail;
};

//! @}

#endif
