#include <Pack/RPSports/RPGolScene/RPGolTree.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCollision.h>
#include <Pack/RPSports/RPGolScene/RPGolCollisionCone.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <cstring>

// NOTE: The functions are written in reverse address order (-inline deferred).

// NOTE: The linker keeps one copy of this function for all of golf, next to its
// first user here. So it was probably a template in a shared header. Here it is
// a plain function that the other units declare themselves. The name is a
// guess.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max) DECOMP_DONT_INLINE;

RPGolTree::RPGolTree()
    : mpModel(NULL),
      mpLodModel(NULL),
      mpDrawModel(NULL),
      mpShadow(NULL),
      mpDrawShadow(NULL) {}

/**
 * @brief Moves a point along a direction
 */
static inline void AddScaled(RPGolVec3* pOut, const RPGolVec3& rVec, f32 t) {
    pOut->x += rVec.x * t;
    pOut->y += rVec.y * t;
    pOut->z += rVec.z * t;
}

/**
 * @brief Selects the model for a camera
 * @details Trees more than 130 meters from the camera use the flat model and
 * have no shadow. There are two exceptions:
 * - The result camera has only the full models, and only of the trees in its
 *   view.
 * - The demo camera has the full models too, except for one area of round trees
 *   on the course "fc16".
 */
void RPGolTree::SelectModel(const RPGolCameraBase* pCamera) {
    bool near = pCamera->IsNearXZ(mPos, 1300.0f);

    if (pCamera->GetType() == RPGolCameraBase::EType_Result) {
        // Leave out the trees outside of the view, seen from ten meters behind
        // the camera (its Z axis points backwards)
        const RPGolVec3& rDir = pCamera->GetDir().z;
        RPGolVec3 pos = pCamera->GetPos();
        AddScaled(&pos, rDir, 100.0f);
        f32 angle = RPGolUtlVec::GetAngle(pos - mPos, rDir, RPGolUtlVec::Y);
        angle = angle > 0.0f ? angle : -angle;

        if (angle < NW4R_MATH_PI / 180.0f * pCamera->GetFovy()) {
            mpDrawModel = mpModel;
            mpDrawShadow = mpShadow;
        } else {
            mpDrawModel = NULL;
            mpDrawShadow = NULL;
        }
    } else if (pCamera->GetType() == RPGolCameraBase::EType_Demo) {
        if (std::strcmp(RPGolConfig::GetCourseName(), "fc16") == 0 &&
            mType == TYPE_ROUND && mPos.z > 1800.0f) {
            mpDrawModel = mpLodModel;
            mpDrawShadow = NULL;
        } else {
            mpDrawModel = mpModel;
            mpDrawShadow = mpShadow;
        }
    } else if (near) {
        mpDrawModel = mpModel;
        mpDrawShadow = mpShadow;
    } else {
        mpDrawModel = mpLodModel;
        mpDrawShadow = NULL;
    }
}

/**
 * @brief Creates one model of a tree
 *
 * @param anim Whether the model can have animations
 */
static inline RPGolModel* CreateModel(RPGolModel::Placement* pPlacement,
                                      int unused, const char* pFileName,
                                      const char* pName, u32 bufferOption,
                                      bool anim) {
    RPGolModel* pModel = new RPGolModel();
    RPGrpHandle handle = RPGolResourceManager::createModel(
        pFileName, RPGolResourceManager::EArchive_GameCommon);

    pModel->Construct(pPlacement, unused, handle, pName, 0, 0, 1, bufferOption,
                      0);
    pModel->GetModel()->SetPriorityOpa(RPGolDrawManager::OPA_TREE);

    if (anim) {
        if (RPGrpModelResManager::GetCurrent()
                ->HasFile<RPGrpModelResManager::Type_ResAnmChr>(handle,
                                                                pName)) {
            pModel->RegistAnim(handle, RPGrpModelAnm::Anm_Chr, pName, true);
        }
        if (RPGrpModelResManager::GetCurrent()
                ->HasFile<RPGrpModelResManager::Type_ResAnmTexSrt>(handle,
                                                                   pName)) {
            pModel->RegistAnim(handle, RPGrpModelAnm::Anm_TexSrt, pName, true);
        }
    }

    return pModel;
}

/**
 * @brief Creates the models, and sets the size for the hit test
 *
 * @param pPlacement Placement in the map data
 * @param unused Unused
 * @param type Tree type (1-5), also the number of the file
 */
void RPGolTree::Create(RPGolModel::Placement* pPlacement, int unused,
                       int type) {
    const char* pFileName = RPGolString::GetInstance()->FormatFixed(
        0, "G3D/glf_tree%d.brres", type);

    mpModel = CreateModel(
        pPlacement, unused, pFileName,
        RPGolString::GetInstance()->FormatFixed(1, "glf_tree%d", type), 0x204,
        true);
    mpLodModel = CreateModel(
        pPlacement, unused, pFileName,
        RPGolString::GetInstance()->FormatFixed(1, "glf_tree%d_LOD", type), 0,
        false);

    mType = type;

    // The texture alone gives the shadow of a round tree. For the others, the
    // alpha of a color register scales it.
    {
        RPGrpHandle handle = RPGolResourceManager::createModel(
            pFileName, RPGolResourceManager::EArchive_GameCommon);
        nw4r::g3d::ResMdl mdl =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResMdl>(
                    handle, RPGolString::GetInstance()->FormatFixed(
                                1, "glf_tree%d_sh", type));
        nw4r::g3d::ResTev tev = mdl.GetResMat(0).GetResTev();

        if (type == TYPE_ROUND) {
            tev.GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXA, GX_CC_ONE,
                                GX_CC_ZERO);
        } else {
            tev.GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXA, GX_CC_A0,
                                GX_CC_ZERO);
        }
        tev.DCStore(false);
    }

    mpShadow = CreateModel(
        pPlacement, unused, pFileName,
        RPGolString::GetInstance()->FormatFixed(1, "glf_tree%d_sh", type), 0,
        false);
    mpShadow->GetModel()->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);

    mPos = pPlacement->pos;
    mScale = pPlacement->scale;

    // Size at a scale of 1
    if (mType == TYPE_ROUND) {
        mTrunkRadius = 6.0f;
        mTrunkHeight = 60.0f;
        mLeafOffset = 100.0f;
        mLeafRadius = 48.0f;
        mLeafHeight = 48.0f;
    } else {
        mTrunkRadius = 4.4f;
        mTrunkHeight = 70.0f;
        mLeafOffset = 40.0f;
        mLeafRadius = 30.0f;
        mLeafHeight = 130.0f;
    }
}

//! Limits a value to a range
f32 RPGolTreeClamp(f32 x, f32 min, f32 max) {
    if (x < min) {
        return min;
    }
    if (x > max) {
        return max;
    }
    return x;
}

/**
 * @brief Plays the animations, and fades the tree when it could block the view
 * @details A tree near the ball limits the alpha to 180. A tree between 70 and
 * 30 units from the camera lowers it from 255 to 64. The player shares this
 * alpha.
 */
void RPGolTree::Calc(const RPGolCameraBase* pCamera) {
    if (mpDrawModel == NULL) {
        return;
    }

    mpModel->UpdateFrame();
    mpLodModel->UpdateFrame();
    mpShadow->UpdateFrame();

    mViewDistSq = pCamera->GetViewDistSqXZ(mPos);
    if (mViewDistSq < 0.0f) {
        return;
    }
    mFadeDistSq = pCamera->GetViewDistSqXZ(mPos);

    // Group 1 is drawn with the alpha of RPGolDrawManager
    mpModel->GetModel()->SetDrawGroup(2);

    if (mIsNear) {
        RPGolDrawManager::GetInstance()->LimitAlpha(180);
        mpModel->GetModel()->SetDrawGroup(1);
    }

    if (mFadeDistSq < 4900.0f) {
        f32 dist = nw4r::math::FSqrt(mFadeDistSq);
        f32 alpha = RPGolTreeClamp(
            RPGolUtlInline::Map(64.0f, 255.0f, 30.0f, 70.0f, dist), 64.0f,
            255.0f);

        RPGolDrawManager::GetInstance()->LimitAlpha(alpha);
        mpModel->GetModel()->SetDrawGroup(1);
    }
}

/**
 * @brief Updates the selected models for drawing
 */
void RPGolTree::CalcModel() {
    if (mpDrawModel == NULL) {
        return;
    }
    if (mViewDistSq < 0.0f) {
        return;
    }

    // GetUnkAC(2) is always 0
    if (RPGolConfig::GetInstance()->GetUnkAC(2) != 3 && mpDrawShadow != NULL) {
        RPGolFieldManager::AddShadowModel(RPGolFieldManager::EShadow_Tree,
                                          mpDrawShadow->GetModel(), TRUE);
        mpDrawShadow->GetModel()->Calc();
    }

    if (mpDrawModel == mpLodModel) {
        mpDrawModel->UpdateBillboardMtx();
    }
    mpDrawModel->Calc();
}

/**
 * @brief Tests a ball against the tree
 *
 * @param rPos Ball position
 * @param[out] pNormal Direction out of the tree. Not set for a cone
 * @param[out] pDepth Depth of the hit. Not set for a cone
 * @param radius Ball radius
 * @return EHit
 */
int RPGolTree::TestHit(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                       f32 radius) {
    RPGolVec2 diff;
    RPGolMath::SubXZ(&diff, mPos, rPos);

    f32 reach = mLeafRadius * mScale.x + radius;
    if (diff.LenSq() > reach * reach) {
        return EHit_None;
    }

    if (mType == TYPE_ROUND) {
        return TestHitRound(rPos, pNormal, pDepth, radius);
    }
    return TestHitPointed(rPos, pNormal, pDepth, radius);
}

/**
 * @brief Tests a ball against a round tree, see TestHit
 * @details Less than three units from the trunk only the trunk counts, not the
 * leaves.
 */
int RPGolTree::TestHitRound(const RPGolVec3& rPos, RPGolVec3* pNormal,
                            f32* pDepth, f32 radius) {
    f32 trunkRadius = mTrunkRadius * mScale.x;
    f32 trunkHeight = mTrunkHeight * mScale.y;

    if (RPGolCollision::TestCylinder(rPos, mPos, radius, 3.0f + trunkRadius,
                                     trunkHeight, NULL, NULL)) {
        return RPGolCollision::TestCylinder(rPos, mPos, radius, trunkRadius,
                                            trunkHeight, pNormal, pDepth)
                   ? EHit_Trunk
                   : EHit_None;
    }

    RPGolVec3 center = mPos;
    center.y += mLeafOffset * mScale.y;
    if (RPGolCollision::TestSphere(rPos, center, radius, mLeafRadius * mScale.x,
                                   pNormal, pDepth)) {
        return EHit_Sphere;
    }

    return EHit_None;
}

/**
 * @brief Tests a ball against a pointed tree, see TestHit
 * @details Less than three units from the trunk only the trunk counts, not the
 * leaves. The leaves ignore the radius of the ball.
 */
int RPGolTree::TestHitPointed(const RPGolVec3& rPos, RPGolVec3* pNormal,
                              f32* pDepth, f32 radius) {
    f32 trunkRadius = mTrunkRadius * mScale.x;
    f32 trunkHeight = mTrunkHeight * mScale.y;

    if (RPGolCollision::TestCylinder(rPos, mPos, radius, 3.0f + trunkRadius,
                                     trunkHeight, NULL, NULL)) {
        return RPGolCollision::TestCylinder(rPos, mPos, radius, trunkRadius,
                                            trunkHeight, pNormal, pDepth)
                   ? EHit_Trunk
                   : EHit_None;
    }

    RPGolVec3 base = mPos;
    base.y += mLeafOffset * mScale.y;
    if (RPGolCollisionCone::Test(rPos, base, mLeafRadius * mScale.x,
                                 mLeafHeight * mScale.y)) {
        return EHit_Cone;
    }

    return EHit_None;
}

/**
 * @brief Checks whether the tree is within four meters of the ball of the
 * player
 */
void RPGolTree::SetupShot() {
    mIsNear =
        nw4r::math::VEC3DistSq(
            &mPos,
            &RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos) <
        1600.0f;
}

const RPGolVec3& RPGolTree::GetPos() const {
    return mpModel->GetPos();
}
