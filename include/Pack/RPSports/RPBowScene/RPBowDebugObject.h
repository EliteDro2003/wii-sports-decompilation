#ifndef RP_SPORTS_BOW_DEBUG_OBJECT_H
#define RP_SPORTS_BOW_DEBUG_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <nw4r/math.h>

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. The name is a placeholder.

/**
 * @brief Base of the Bowling scene objects that RPBowObjManager holds
 * @details RPBowObjManager resets, draws and updates every object through
 * this interface. Its vtable is at 0x803CA3C4 and its own bodies are in
 * RPBowObjManager.cpp. The destructor is inline, so derived destructors test
 * `this` twice before calling ~RP_DEBUG_STUB_1.
 */
class RPBowDebugObject : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPBowDebugObject() {} // at 0x8

    virtual void Reset();                          // at 0xC
    virtual void Draw(nw4r::math::MTX34* pViewMtx); // at 0x10
    virtual void Update();                         // at 0x14
    virtual void fn_80316418();                    // at 0x18
    virtual void SetVisible(bool visible);         // at 0x1C
    virtual void SetDrawGroup(u8 group);           // at 0x20
};

//! @}

#endif
