#ifndef RP_UTILITY_MODEL_H
#define RP_UTILITY_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Model with a position, orientation and scale
 */
class RPUtlModel : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Sets the draw group used when Construct is given -1
     */
    static void SetDefaultDrawGroup(s32 group);

    RPUtlModel();
    virtual ~RPUtlModel() {} // at 0x8

    /**
     * @brief Constructs the model
     *
     * @param handle Model resource handle
     * @param pName Model name
     * @param viewNo View number
     * @param drawGroup Draw group (-1 for the default)
     * @param drawScene Draw scene
     * @param bufferOption Model buffer option
     */
    void Construct(u16 handle, const char* pName, s32 viewNo, s32 drawGroup,
                   u8 drawScene, u32 bufferOption);

    /**
     * @brief Applies the transform and updates the model
     */
    void Calc();

    void Entry();

    RPGrpModel* GetModel() const {
        return mpModel;
    }
    const nw4r::math::VEC3& GetPos() const {
        return mPos;
    }
    void SetModel(RPGrpModel* pModel) {
        mpModel = pModel;
    }
    void SetPos(const nw4r::math::VEC3& rPos) {
        mPos.x = rPos.x;
        mPos.y = rPos.y;
        mPos.z = rPos.z;
    }
    void SetDir(const RPUtlDir& rDir) {
        mDir = rDir;
    }

    nw4r::math::VEC3* ReferPos() {
        return &mPos;
    }
    RPUtlDir* ReferDir() {
        return &mDir;
    }

public:
    RPGrpModel* mpModel;           // at 0x4
    nw4r::math::VEC3 mPos;         // at 0x8
    RPUtlDir mDir;                 // at 0x14
    nw4r::math::VEC3 mScale;       // at 0x38

protected:
    static s32 sDefaultDrawGroup;
};

//! @}

#endif
