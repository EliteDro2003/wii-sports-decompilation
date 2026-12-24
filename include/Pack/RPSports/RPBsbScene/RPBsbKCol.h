#ifndef RP_SPORTS_BSB_KCOL_H
#define RP_SPORTS_BSB_KCOL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>

#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPUtlCollisionModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision model of the stadium
 * @details Base class of RPBsbField, which loads the model of the stadium and
 * decides how the ball reacts to a contact.
 *
 * The model consists of prisms, one per triangle. Each has an attribute, which
 * says what part of the stadium it is (RPBsbField::EAttribute).
 */
class RPBsbKCol {
public:
    /**
     * @brief What a sphere touches
     */
    struct Result {
        Result() : ignoreAttribute(13), isSolid(true), hasTouched(false) {}

        RPUtlVec3 push;      // at 0x0, vector out of the collision model
        int attribute;       // at 0xC, of the prism with the smallest depth
        u32 ignoreAttribute; // at 0x10, set before Check, 13 is no EAttribute
        bool isSolid;        // at 0x14, set by RPBsbField, a ball bounces off
        bool hasTouched;     // at 0x15, set by RPBsbField, never read
    };

public:
    RPBsbKCol();
    virtual ~RPBsbKCol(); // at 0x8

    virtual BOOL Check(Result* pResult, const nw4r::math::VEC3* pPos,
                       f32 radius); // at 0xC

    virtual void Create(); // at 0x10

    void Load(const char* pName);

private:
    RPUtlCollisionModel* mpModel; // at 0x4
};

//! @}

#endif
