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
        int unk0;                   // at 0x0
        int unk4;                   // at 0x4
        nw4r::math::_VEC3 pos;   // at 0x8
        nw4r::math::_VEC3 scale; // at 0x14
        nw4r::math::_VEC3 dirZ;  // at 0x20
        nw4r::math::_VEC3 dirY;  // at 0x2C
        nw4r::math::_VEC3 dirX;  // at 0x38
    };

public:
    RPGolModel();
    virtual ~RPGolModel(); // at 0x8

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
    void Construct(const Placement* pPlacement, int unused, RPGrpHandle handle,
                   const char* pName, int group, int scene, int view,
                   u32 bufferOption, u32 typeOption);
    /**
     * @brief Creates the model without a placement
     */
    void Construct(RPGrpHandle handle, const char* pName, int group, int scene,
                   int view, u32 bufferOption, u32 typeOption);

    void SetPlacement(const Placement* pPlacement);

    /**
     * @brief Binds an animation
     */
    void RegistAnim(RPGrpHandle handle, int type, const char* pName, bool play);
    void UpdateFrame();
    /**
     * @brief Gives the orientation, position and scale to the model
     */
    void UpdateMtx();
    /**
     * @brief Calculates the model and adds it to the draw list
     */
    void Calc();

    RPGrpModel* GetModel() const {
        return mpModel;
    }
    void SetModel(RPGrpModel* pModel);

    RPGolDir& GetDir() const {
        return *mpDir;
    }
    nw4r::math::VEC3& GetPos() const {
        return *mpPos;
    }

protected:
    RPGrpModel* mpModel;           // at 0x4
    const Placement* mpPlacement;  // at 0x8
    RPGolDir mDir;                 // at 0xC
    nw4r::math::VEC3 mPos;         // at 0x30
    nw4r::math::VEC3 mScale;       // at 0x3C
    RPGolDir* mpDir;               // at 0x48, points to mDir
    nw4r::math::VEC3* mpPos;       // at 0x4C, points to mPos
};

//! @}

#endif
