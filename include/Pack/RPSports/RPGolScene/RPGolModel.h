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
 */
class RPGolModel : public RPGolDebugObject {
public:
    /**
     * @brief Placement of a model in the course data
     */
    struct Placement {
        int unk0;                // at 0x0
        int unk4;                // at 0x4
        nw4r::math::VEC3 pos;    // at 0x8
        nw4r::math::VEC3 scale;  // at 0x14
        nw4r::math::VEC3 dirZ;   // at 0x20
        nw4r::math::VEC3 dirY;   // at 0x2C
        nw4r::math::VEC3 dirX;   // at 0x38
    };

public:
    RPGolModel();
    virtual ~RPGolModel() {} // at 0x8

    /**
     * @brief Creates the model at a placement
     *
     * @param pPlacement Placement in the course data
     * @param handle Model resource
     * @param pName Model name
     * @param group Draw group (0-2)
     * @param scene Draw scene
     * @param view View number
     * @param bufferOption Buffer option of RPGrpModel::Construct
     * @param typeOption Type option of RPGrpModel::Construct
     */
    void Construct(Placement* pPlacement, int unused, RPGrpHandle handle,
                   const char* pName, int group, int scene, int view,
                   u32 bufferOption, u32 typeOption);
    /**
     * @brief Creates the model without a placement
     */
    void Construct(RPGrpHandle handle, const char* pName, int group, int scene,
                   int view, u32 bufferOption, u32 typeOption, int unused);

    void SetPlacement(Placement* pPlacement);

    /**
     * @brief Binds an animation
     */
    void RegistAnim(RPGrpHandle handle, RPGrpModelAnm::Anm anm,
                    const char* pName, bool play);
    void UpdateFrame();
    /**
     * @brief Gives the orientation, position and scale to the model
     */
    void UpdateMtx();
    /**
     * @brief Calculates the model and adds it to the draw list
     */
    void Calc();

    /**
     * @brief Makes the billboard matrix face against a direction
     */
    static void CalcBillboard(const RPGolDir& rDir);
    /**
     * @brief Gives the billboard matrix, the position and the scale to the
     * model
     */
    void UpdateBillboardMtx();

    /**
     * @brief Sets one TEV constant color of every material
     */
    void SetTevKColor(int idx, const GXColor& rColor);
    /**
     * @brief Sets one TEV color of every material
     */
    void SetTevColor(int idx, const GXColorS10& rColor);
    /**
     * @brief Sets one TEV color of one material
     */
    void SetTevColor(const char* pMaterialName, int idx,
                     const GXColorS10& rColor);

    /**
     * @brief Copies the orientation, position and scale of another model
     */
    void CopyTransform(const RPGolModel& rModel);
    void ReplaceTexture(const char* pName, const EGG::ResTIMG* pTexture);
    /**
     * @brief Sets whether every material writes to the depth buffer
     */
    void SetZUpdate(bool update);
    void SetReverseCulling(BOOL reverse);

    RPGrpModel* GetModel() const {
        return mpModel;
    }
    /**
     * @brief Sets the model
     *
     * @note The original passes the name, but the function ignores it.
     *
     * @param pModel Model
     * @param pName Model name (not used)
     */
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

    //! Matrix that all billboards share
    static nw4r::math::MTX34 sBillboardMtx;

protected:
    RPGrpModel* mpModel;           // at 0x4
    Placement* mpPlacement;        // at 0x8
    RPGolDir mDir;                 // at 0xC
    RPGolVec3 mPos;                // at 0x30
    RPGolVec3 mScale;              // at 0x3C
    RPGolDir* mpDir;               // at 0x48, points to mDir
    RPGolVec3* mpPos;              // at 0x4C, points to mPos
};

//! @}

#endif
