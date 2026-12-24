#ifndef RP_SPORTS_GOL_MODEL_H
#define RP_SPORTS_GOL_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Golf model with its own orientation, position and scale
 * @details It wraps an RPGrpModel. In each frame the owner calls UpdateFrame
 * for the animations, UpdateMtx after a change of the place, and Calc to draw
 * it. Most golf objects derive from this class or hold one.
 */
class RPGolModel : public RPGolDebugObject {
public:
    /**
     * @brief Placement of a model in the course data
     * @details This is the start of an RPUtlMapData::Object, which has a
     * different view on the same bytes.
     */
    struct Placement {
        int type;               // at 0x0, RPGolFieldManager::EObject
        int unk4;               // at 0x4, the first byte is the object group
        nw4r::math::VEC3 pos;   // at 0x8
        nw4r::math::VEC3 scale; // at 0x14
        nw4r::math::VEC3 dirZ;  // at 0x20
        nw4r::math::VEC3 dirY;  // at 0x2C
        nw4r::math::VEC3 dirX;  // at 0x38
    };

public:
    RPGolModel();
    virtual ~RPGolModel() {} // at 0x8

    void Construct(Placement* pPlacement, int unused, RPGrpHandle handle,
                   const char* pName, int group, int scene, int viewNum,
                   u32 bufferOption, u32 typeOption);
    void Construct(RPGrpHandle handle, const char* pName, int group, int scene,
                   int viewNum, u32 bufferOption, u32 typeOption, int unused);

    void SetPlacement(Placement* pPlacement);

    void RegistAnim(RPGrpHandle handle, RPGrpModelAnm::Anm anm,
                    const char* pName, bool play);
    void UpdateFrame();
    void UpdateMtx();
    void Calc();

    static void CalcBillboard(const RPGolDir& rDir);
    void UpdateBillboardMtx();

    void SetTevKColor(int idx, const GXColor& rColor);
    void SetTevColor(int idx, const GXColorS10& rColor);
    void SetTevColor(const char* pMaterialName, int idx,
                     const GXColorS10& rColor);

    void CopyTransform(const RPGolModel& rModel);
    void ReplaceTexture(const char* pName, const EGG::ResTIMG* pTexture);
    void SetZUpdate(bool update);
    void SetReverseCulling(BOOL reverse);

    RPGrpModel* GetModel() const {
        return mpModel;
    }
    void SetModel(RPGrpModel* pModel, const char* pName);

    RPGolDir& GetDir() const {
        return *mpDir;
    }
    RPGolVec3& GetPos() const {
        return *mpPos;
    }
    const RPGolVec3& GetScale() const {
        return mScale;
    }
    void SetScale(const RPGolVec3& rScale) {
        mScale = rScale;
    }
    void SetScale(f32 scale) {
        mScale.x = mScale.y = mScale.z = scale;
    }

    // NOTE: Names are guesses (RPGolAvatar)
    void SetTransform(const RPGolDir& rDir, const RPGolVec3& rPos) {
        mDir = rDir;
        mPos = rPos;
    }
    void SetMtx(const nw4r::math::MTX34& rMtx) {
        mDir.x.Set(rMtx._00, rMtx._10, rMtx._20);
        mDir.y.Set(rMtx._01, rMtx._11, rMtx._21);
        mDir.z.Set(rMtx._02, rMtx._12, rMtx._22);
        mPos.Set(rMtx._03, rMtx._13, rMtx._23);
    }

private:
    void SetPlacementImpl(Placement* pPlacement);
    void SetupModel(int group, int scene);

    //! Matrix that all billboards share, see CalcBillboard
    static nw4r::math::MTX34 sBillboardMtx;

protected:
    RPGrpModel* mpModel;    // at 0x4
    Placement* mpPlacement; // at 0x8, NULL for a model without one
    RPGolDir mDir;          // at 0xC
    RPGolVec3 mPos;         // at 0x30
    RPGolVec3 mScale;       // at 0x3C
    RPGolDir* mpDir;        // at 0x48, points to mDir
    RPGolVec3* mpPos;       // at 0x4C, points to mPos
};

//! @}

#endif
