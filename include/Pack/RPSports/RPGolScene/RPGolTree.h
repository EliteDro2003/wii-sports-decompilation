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

    //! Type of the round trees. The other trees are pointed
    enum { TYPE_ROUND = 1 };

public:
    RPGolTree();
    virtual ~RPGolTree() {} // at 0x8

    /**
     * @brief Selects the model for a camera
     */
    void SelectModel(const RPGolCameraBase* pCamera);
    /**
     * @brief Creates the models
     *
     * @param pPlacement Placement in the course data
     * @param unused Unused
     * @param type Tree type
     */
    void Create(RPGolModel::Placement* pPlacement, int unused, int type);
    void Calc(const RPGolCameraBase* pCamera);
    /**
     * @brief Draws the models
     */
    void CalcModel();

    /**
     * @brief Tests a ball against the tree
     *
     * @param rPos Ball position
     * @param[out] pNormal Direction out of the tree
     * @param[out] pDepth Depth of the hit
     * @param radius Ball radius
     * @return EHit
     */
    int TestHit(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                f32 radius);

    /**
     * @brief Checks whether the tree is close to the ball of the player
     */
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
    int mType;                // at 0x18
    RPGolModel* mpModel;      // at 0x1C
    RPGolModel* mpLodModel;   // at 0x20, billboard
    RPGolModel* mpDrawModel;  // at 0x24, one of the two models above, or NULL
    RPGolModel* mpShadow;     // at 0x28
    RPGolModel* mpDrawShadow; // at 0x2C, mpShadow or NULL
    RPGolVec3 mPos;           // at 0x30
    RPGolVec3 mScale;         // at 0x3C
    bool mIsNear;             // at 0x48, whether it is close to the player
    f32 unk4C;                // at 0x4C, distance to the camera, squared
    f32 unk50;                // at 0x50, same as unk4C
};

//! @}

#endif
