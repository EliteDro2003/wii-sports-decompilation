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
 * @details It wraps an RPGrpModel. The owner sets the place, then calls Calc
 * and Entry in each frame. Tennis and the background of the title use it.
 */
class RPUtlModel : public RP_DEBUG_STUB_2 {
public:
    static void SetDefaultDrawGroup(s32 group);

    RPUtlModel();
    virtual ~RPUtlModel() {} // at 0x8

    void Construct(u16 handle, const char* pName, s32 viewNum, s32 drawGroup,
                   u8 drawScene, u32 bufferOption);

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
    RPGrpModel* mpModel;     // at 0x4
    nw4r::math::VEC3 mPos;   // at 0x8
    RPUtlDir mDir;           // at 0x14
    nw4r::math::VEC3 mScale; // at 0x38

protected:
    static s32 sDefaultDrawGroup;
};

//! @}

#endif
