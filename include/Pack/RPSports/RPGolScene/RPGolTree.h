#ifndef RP_SPORTS_GOL_TREE_H
#define RP_SPORTS_GOL_TREE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tree on the course
 * @details RPGolFieldManager owns one for each tree in the map data. Each tree
 * selects the full model, a flat model that faces the camera, or none
 * (SelectModel). This happens when the shot, place or demo camera starts, and
 * in each frame of the result camera. The zoom and pursuit cameras keep the
 * selection. A tree that could block the view moves into the layer that
 * RPGolDrawManager draws with its alpha (Calc).
 *
 * For the hit test, the trunk is a cylinder. The leaves are a sphere or a cone.
 */
class RPGolTree : public RPGolDebugObject {
public:
    /**
     * @brief Part of the tree that the ball hits
     */
    enum EHit {
        EHit_None,
        EHit_Trunk,
        EHit_Sphere, //!< Leaves of a round tree
        EHit_Cone,   //!< Leaves of a pointed tree
    };

    //! Type of the round trees. The other types (2-5) are pointed
    enum { TYPE_ROUND = 1 };

public:
    RPGolTree();
    virtual ~RPGolTree() {} // at 0x8

    void SelectModel(const RPGolCameraBase* pCamera);
    void Create(RPGolModel::Placement* pPlacement, int unused, int type);
    void Calc(const RPGolCameraBase* pCamera);
    void CalcModel();

    int TestHit(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                f32 radius);

    void SetupShot();

    const RPGolVec3& GetPos() const;

private:
    int TestHitRound(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius) DECOMP_DONT_INLINE;
    int TestHitPointed(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                       f32 radius) DECOMP_DONT_INLINE;

    f32 mTrunkRadius;         // at 0x4
    f32 mTrunkHeight;         // at 0x8
    f32 mLeafOffset;          // at 0xC, height of the leaves above the ground
    f32 mLeafRadius;          // at 0x10
    f32 mLeafHeight;          // at 0x14, pointed trees only
    int mType;                // at 0x18, 1-5
    RPGolModel* mpModel;      // at 0x1C
    RPGolModel* mpLodModel;   // at 0x20, flat, faces the camera
    RPGolModel* mpDrawModel;  // at 0x24, one of the two models above, or NULL
    RPGolModel* mpShadow;     // at 0x28
    RPGolModel* mpDrawShadow; // at 0x2C, mpShadow or NULL
    RPGolVec3 mPos;           // at 0x30
    RPGolVec3 mScale;         // at 0x3C
    bool mIsNear;             // at 0x48, close to the ball of the player
    //! Squared distance on the ground, as it appears in the view of the camera
    //! (RPGolCameraBase::GetViewDistSqXZ). Both have the same value.
    f32 mViewDistSq; // at 0x4C
    f32 mFadeDistSq; // at 0x50
};

//! @}

#endif
