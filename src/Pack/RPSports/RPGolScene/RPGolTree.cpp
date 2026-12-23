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
// first user here. That looks like a template of a shared header. It is a plain
// function for now, because the other units declare it by this name.
extern "C" f32 fn_8029683C(f32 x, f32 min, f32 max) DECOMP_DONT_INLINE;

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

void RPGolTree::SelectModel(const RPGolCameraBase* pCamera) {
    bool near = pCamera->IsNearXZ(mPos, 1300.0f);

    if (pCamera->GetType() == RPGolCameraBase::EType_Result) {
        // Leave out the trees outside of the view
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
    pModel->GetModel()->SetUnk3(RPGolDrawManager::UNK3_TREE);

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

f32 fn_8029683C(f32 x, f32 min, f32 max) {
    if (x < min) {
        return min;
    }
    if (x > max) {
        return max;
    }
    return x;
}

void RPGolTree::Calc(const RPGolCameraBase* pCamera) {
    if (mpDrawModel == NULL) {
        return;
    }

    mpModel->UpdateFrame();
    mpLodModel->UpdateFrame();
    mpShadow->UpdateFrame();

    unk4C = pCamera->GetViewDistSqXZ(mPos);
    if (unk4C < 0.0f) {
        return;
    }
    unk50 = pCamera->GetViewDistSqXZ(mPos);

    mpModel->GetModel()->SetDrawGroup(2);

    if (mIsNear) {
        RPGolDrawManager::GetInstance()->LimitAlpha(180);
        mpModel->GetModel()->SetDrawGroup(1);
    }

    if (unk50 < 4900.0f) {
        // NOTE: Nonmatching. The original puts 30 behind 191 in the constants
        // and swaps the registers of 30 and zero. About 40 forms were tried
        // (constants in locals, references or as integers, other forms of Map).
        // The MapRange of RPGolWind.cpp gives the constants, but swaps the
        // registers of the distance and zero.
        f32 dist = nw4r::math::FSqrt(unk50);
        f32 alpha = fn_8029683C(
            RPGolUtlInline::Map(dist, 30.0f, 70.0f, 64.0f, 255.0f), 64.0f,
            255.0f);

        RPGolDrawManager::GetInstance()->LimitAlpha(alpha);
        mpModel->GetModel()->SetDrawGroup(1);
    }
}

void RPGolTree::CalcModel() {
    if (mpDrawModel == NULL) {
        return;
    }
    if (unk4C < 0.0f) {
        return;
    }

    if (RPGolConfig::GetInstance()->GetUnkAC(2) != 3 && mpDrawShadow != NULL) {
        RPGolFieldManager::AddShadowModel(1, mpDrawShadow->GetModel(), TRUE);
        mpDrawShadow->GetModel()->Calc();
    }

    if (mpDrawModel == mpLodModel) {
        mpDrawModel->UpdateBillboardMtx();
    }
    mpDrawModel->Calc();
}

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
