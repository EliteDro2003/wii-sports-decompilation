#ifndef RP_UTILITY_COLLISION_MODEL_H
#define RP_UTILITY_COLLISION_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlKcl.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief KCL collision model that collects the prisms a sphere touches
 */
class RPUtlCollisionModel {
public:
    /**
     * @brief One prism the sphere touches
     */
    struct Contact {
        nw4r::math::VEC3 pos;    // at 0x0
        nw4r::math::VEC3 normal; // at 0xC
        f32 depth;               // at 0x18
        u16 attribute;           // at 0x1C
    };

public:
    RPUtlCollisionModel() : mpKcl(NULL) {}

    /**
     * @brief Copies the KCL header and turns its offsets into pointers
     *
     * @param pFile KCL file
     */
    void Init(RPUtlKclHeader* pFile);

    /**
     * @brief Collects every prism a sphere touches
     *
     * @param pContacts Output array
     * @param maxContacts Size of the output array
     * @param pPos Sphere center
     * @param radius Sphere radius
     * @return Number of prisms touched (may exceed maxContacts)
     */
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
