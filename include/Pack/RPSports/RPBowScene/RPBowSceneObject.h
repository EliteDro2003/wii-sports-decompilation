#ifndef RP_SPORTS_BOW_SCENE_OBJECT_H
#define RP_SPORTS_BOW_SCENE_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <nw4r/math.h>

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. The name is a guess.

/**
 * @brief Base of the Bowling scene objects that RPBowObjManager holds
 * @details RPBowObjManager resets, draws and updates every object through
 * this interface. The bodies are in RPBowObjManager.cpp.
 *
 * MATCH: the destructor must be inline.
 */
class RPBowSceneObject : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPBowSceneObject() {} // at 0x8

    virtual void Reset();                          // at 0xC
    virtual void Draw(nw4r::math::MTX34* pViewMtx); // at 0x10
    virtual void Update();                         // at 0x14
    virtual void fn_80316418();                    // at 0x18, empty, not used
    virtual void SetVisible(bool visible);         // at 0x1C
    virtual void SetDrawGroup(u8 group);           // at 0x20
};

//! @}

#endif
