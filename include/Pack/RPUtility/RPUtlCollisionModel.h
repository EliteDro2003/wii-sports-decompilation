#ifndef RP_UTILITY_COLLISION_MODEL_H
#define RP_UTILITY_COLLISION_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlKcl.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief KCL collision model that collects all prisms a sphere touches
 * @details The field collision of Baseball uses it (RPBsbKCol).
 */
class RPUtlCollisionModel {
public:
    /**
     * @brief One prism the sphere touches
     */
    struct Contact {
        nw4r::math::VEC3 pos;    // at 0x0, first corner of the prism
        nw4r::math::VEC3 normal; // at 0xC, normal of the face
        f32 depth;               // at 0x18, how far the sphere is below it
        u16 attribute;           // at 0x1C
    };

public:
    RPUtlCollisionModel() : mpKcl(NULL) {}

    void Init(RPUtlKclHeader* pFile);

    int CheckSphere(Contact* pContacts, int maxContacts,
                    const nw4r::math::VEC3* pPos, f32 radius) const;

private:
    BOOL TestPrism(Contact* pContacts, int* pNum, int maxContacts,
                   RPUtlKclPrism* pPrism, nw4r::math::VEC3* pPos,
                   f32 radius) const;

private:
    RPUtlKclHeader* mpKcl; // at 0x0
    RPUtlKclHeader mKcl;   // at 0x4
};

//! @}

#endif
