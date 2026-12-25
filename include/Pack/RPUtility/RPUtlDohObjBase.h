#ifndef RP_UTILITY_DOH_OBJ_BASE_H
#define RP_UTILITY_DOH_OBJ_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. The class name comes from the
// name of the unit, the other names are guesses.

/**
 * @brief Base of the objects of Boxing, such as the boxers and the ring
 * @details The constructor adds the object to the list of all objects.
 * Activated objects also join a list that ClearActive empties.
 *
 * RPUtlDohObjMgrBase, the object manager, calls the hooks. Create, LoadResource
 * and Exit go to every object, the others only to the active ones. All of them
 * do nothing here.
 */
class RPUtlDohObjBase : public RP_DEBUG_STUB_1 {
    friend class RPUtlDohObjMgrBase;

public:
    /**
     * @brief Empties the active list
     */
    static void ClearActive();

    RPUtlDohObjBase();
    virtual ~RPUtlDohObjBase() {} // at 0x8

    //! Creates the parts, after all objects were constructed
    virtual void Create() {}       // at 0xC
    virtual void LoadResource() {} // at 0x10
    //! Runs when the manager has chosen the active objects
    virtual void Reset() {}        // at 0x14
    //! Updates the object. Boxing skips it during a replay
    virtual void Calc() {}         // at 0x18
    //! Runs after Calc and before the physics steps, in a replay too
    virtual void CalcPhysics() {}  // at 0x1C
    //! Runs after the physics, before the models are entered into the scene
    virtual void Entry() {}        // at 0x20
    //! Runs when the scene ends
    virtual void Exit() {}         // at 0x24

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

    RPUtlDohObjBase* mpNextActive; // at 0x4
    RPUtlDohObjBase* mpNext;       // at 0x8
    u16 mFlags;                    // at 0xC

    static RPUtlDohObjBase* spActiveHead;
    static RPUtlDohObjBase* spActiveTail;
    static RPUtlDohObjBase* spHead;
    static RPUtlDohObjBase* spTail;
};

//! @}

#endif
