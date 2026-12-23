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
 */
class RPBsbKCol {
public:
    /**
     * @brief What a sphere touches
     */
    struct Result {
        Result() : ignoreAttribute(13), unk14(true), unk15(false) {}

        RPUtlVec3 push;        // at 0x0, vector out of the collision model
        u32 attribute;         // at 0xC, attribute of the nearest prism
        u32 ignoreAttribute;   // at 0x10, attribute to skip
        bool unk14;            // at 0x14
        bool unk15;            // at 0x15
    };

public:
    RPBsbKCol();
    virtual ~RPBsbKCol(); // at 0x8

    /**
     * @brief Tests a sphere against the model
     *
     * @return Whether the sphere touches the model
     */
    virtual BOOL Check(Result* pResult, const nw4r::math::VEC3* pPos,
                       f32 radius); // at 0xC

    /**
     * @brief Creates the collision model
     */
    virtual void Create(); // at 0x10

    /**
     * @brief Loads the collision model from the stage archive
     *
     * @param pName File name
     */
    void Load(const char* pName);

private:
    RPUtlCollisionModel* mpModel; // at 0x4
};

//! @}

#endif
