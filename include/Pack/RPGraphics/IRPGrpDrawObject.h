#ifndef RP_GRAPHICS_I_DRAW_OBJECT_H
#define RP_GRAPHICS_I_DRAW_OBJECT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_graphics
//! @{

/**
 * @brief Interface for renderable objects
 */
class IRPGrpDrawObject {
private:
    //! Next renderable in the linked list
    IRPGrpDrawObject* mpNext; // at 0x0

public:
    /**
     * @brief Constructor
     */
    IRPGrpDrawObject() : mpNext(NULL) {}

    /**
     * @brief Destructor
     */
    virtual ~IRPGrpDrawObject() {} // at 0x8

    /**
     * @brief Gets the next renderable in the linked list
     */
    IRPGrpDrawObject* GetNext() const {
        return mpNext;
    }
    /**
     * @brief Sets the next renderable in the linked list
     */
    void SetNext(IRPGrpDrawObject* pObject) {
        mpNext = pObject;
    }

    /**
     * @brief Standard draw pass
     */
    virtual void UserDraw() {} // at 0xC

    /**
     * @brief Additional draw pass for debugging
     */
    virtual void DebugDraw() {} // at 0x10
};

//! @}

#endif
