#include <Pack/RPSports/RPGolScene/RPGolTarget.h>

#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlUnit.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <revolution/MTX.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

//! Number of rings in a target
static const int RING_NUM = 4;

static const char* sResourceName = "G3D/glf_mato.brres";

//! Names of the animations that move the targets on the water
static const char* sMoveAnmNames[RPGolTarget::EType_Max] = {
    "",
    "glf_mato_B",
    "glf_mato_C",
    "glf_mato_D",
};

//! Letters of the target types in the model names
static const char sTypeLetters[RPGolTarget::EType_Max] = {'A', 'B', 'C', 'D'};

//! Points of every ring, from the inside. A 0 ends the target
static const int sRingScores[RPGolTarget::EType_Max][RING_NUM] = {
    {100, 50, 25, 10},
    {50, 25, 10, 0},
    {75, 50, 25, 0},
    {10, 0, 0, 0},
};

//! Height of the targets, at a scale of 1
static f32 sHeight = RPGolUtlUnit::FromYard(2.0f);
//! Radius of every ring, at a scale of 1
static f32 sRingRadii[RING_NUM] = {
    RPGolUtlUnit::FromYard(5.0f),
    RPGolUtlUnit::FromYard(15.0f),
    RPGolUtlUnit::FromYard(25.0f),
    RPGolUtlUnit::FromYard(35.0f),
};

RPGolTarget::RPGolTarget() {
    mpModel = new RPGolModel();
    mpMapModel = new RPGolModel();
    mpWater = NULL;
    mpWave = NULL;
    mpMapWave = NULL;
}

/**
 * @brief Creates the models
 *
 * @param pPlacement Placement in the map data
 * @param unused Unused
 * @param type Target type (EType)
 */
void RPGolTarget::Create(RPGolModel::Placement* pPlacement, int unused,
                         int type) {
    mHandle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    const char* pName =
        RPGolString::GetInstance()->Format("glf_mato_%c", sTypeLetters[type]);
    const char* pWaterName = RPGolString::GetInstance()->Format(
        "glf_matoWATER_%c", sTypeLetters[type]);
    const char* pWaveName = RPGolString::GetInstance()->Format(
        "glf_matoWAVE_%c", sTypeLetters[type]);

    mpModel->Construct(pPlacement, unused, mHandle, pName, 0, 0, 1, 0, 0);
    if (type != EType_A) {
        mpModel->RegistAnim(mHandle, RPGrpModelAnm::Anm_Chr, pName, true);
    }
    mpModel->GetModel()->SetPriorityXlu(RPGolDrawManager::XLU_TARGET);

    if (type != EType_A) {
        mpWave = new RPGolModel();
        mpWave->Construct(pPlacement, unused, mHandle, pWaveName, 1, 0, 1, 0,
                          0);
        mpWave->RegistAnim(mHandle, RPGrpModelAnm::Anm_TexSrt, pWaveName, true);
        mpWave->GetModel()->SetPriorityXlu(RPGolDrawManager::XLU_TARGET_WAVE);
    }

    if (type != EType_A) {
        mpWater = new RPGolModel();
        mpWater->Construct(pPlacement, unused, mHandle, pWaterName, 1, 0, 1, 0,
                           0);
        mpWater->RegistAnim(mHandle, RPGrpModelAnm::Anm_TexSrt, pWaterName,
                            true);
        mpWater->GetModel()->SetPriorityXlu(RPGolDrawManager::XLU_TARGET_WATER);
    }

    mpMapModel->Construct(pPlacement, unused, mHandle, pName, 0, 1, 1, 0, 0);
    if (type != EType_A) {
        mpMapModel->RegistAnim(mHandle, RPGrpModelAnm::Anm_Chr, pName, true);
    } else {
        // Raise the model for the map by ten meters
        mpMapModel->GetPos() =
            mpMapModel->GetPos() + RPGolVec3(0.0f, 100.0f, 0.0f);
        mpMapModel->UpdateMtx();
    }

    if (type != EType_A) {
        mpMapWave = new RPGolModel();
        mpMapWave->Construct(pPlacement, unused, mHandle, pWaveName, 0, 1, 1, 0,
                             0);
        mpMapWave->RegistAnim(mHandle, RPGrpModelAnm::Anm_TexSrt, pWaveName,
                              true);
    }

    mType = type;
}

/**
 * @brief Updates the models (also while the game is stopped)
 *
 * @param isMapHidden Whether to leave out the models for the map
 */
void RPGolTarget::CalcModel(BOOL isMapHidden) {
    mpModel->Calc();
    if (!isMapHidden) {
        mpMapModel->Calc();
    }

    if (mType != EType_A) {
        mpWave->Calc();
        if (!isMapHidden) {
            mpMapWave->Calc();
        }

        mpWater->Calc();
    }
}

/**
 * @brief Moves a floating target
 */
void RPGolTarget::Calc() {
    if (mType == EType_A) {
        return;
    }

    mpModel->UpdateFrame();
    mpWave->UpdateFrame();
    mpWater->UpdateFrame();
    mpMapModel->UpdateFrame();
    mpMapWave->UpdateFrame();

    f32 frame = mpModel->GetModel()->GetModelAnm()->GetFrame(
        RPGrpModelAnm::Anm_Chr, 0);

    RPGrpModelResManager::GetCurrent()->GetResultTransform(
        mHandle, sMoveAnmNames[mType], 0, frame,
        reinterpret_cast<EGG::Matrix34f*>(&mMtx), NULL, NULL, NULL);
}

const RPGolVec3& RPGolTarget::GetPos() const {
    return mpModel->GetPos();
}

/**
 * @brief Tests a ball against the target
 * @details A ball below the top, inside the rings with points, counts as a hit.
 * In the outer one of these rings it hits the side, if it is deeper in the
 * target than away from the edge.
 *
 * @param rPos Ball position
 * @param radius Ball radius
 * @param[out] pNormal Direction out of the target
 * @param[out] pDepth Depth of the hit
 * @param[out] pScore Points, 0 for the side
 * @param[out] pLocalPos Position in the space of the target. Not set for
 * type A
 */
BOOL RPGolTarget::TestHit(const RPGolVec3& rPos, f32 radius, RPGolVec3* pNormal,
                          f32* pDepth, int* pScore, RPGolVec3* pLocalPos) {
    // Position in the space of the target
    RPGolVec3 rel = rPos - mpModel->GetPos();
    f32 scaleX = mpModel->GetScale().x;
    f32 scaleY = mpModel->GetScale().y;
    nw4r::math::MTX34 mtx;

    if (mType != EType_A) {
        f32 frame = mpModel->GetModel()->GetModelAnm()->GetFrame(
            RPGrpModelAnm::Anm_Chr, 0);

        RPGrpModelResManager::GetCurrent()->GetResultTransform(
            mHandle, sMoveAnmNames[mType], 0, frame,
            reinterpret_cast<EGG::Matrix34f*>(&mtx), NULL, NULL, NULL);

        nw4r::math::MTX34 inv;
        PSMTXInverse(mtx, inv);
        PSMTXMultVec(inv, rel, rel);

        pLocalPos->x = rel.x;
        pLocalPos->y = rel.y;
        pLocalPos->z = rel.z;
    }

    BOOL hit = FALSE;
    f32 depth = sHeight * scaleY + radius - rel.y;
    if (depth < 0.0f) {
        return FALSE;
    }

    // Find the ring
    RPGolVec2 xz(rel.x, rel.z);
    f32 dist = nw4r::math::FSqrt(xz.LenSq());

    for (int i = 0; i < RING_NUM; i++) {
        if (sRingScores[mType][i] == 0) {
            break;
        }

        f32 inside = scaleX * sRingRadii[i] - dist;
        if (inside > 0.0f) {
            BOOL isLast =
                i == RING_NUM - 1 || sRingScores[mType][i + 1] == 0;

            if (isLast && depth > inside) {
                // Side of the target
                rel.y = 0.0f;
                RPGolUtlVec::Normalize(rel, pNormal);
                *pDepth = inside;
                *pScore = 0;
            } else {
                pNormal->x = 0.0f;
                pNormal->y = 1.0f;
                pNormal->z = 0.0f;
                *pDepth = depth;
                *pScore = sRingScores[mType][i];
            }

            hit = TRUE;
            break;
        }
    }

    if (!hit) {
        return FALSE;
    }

    if (mType != EType_A) {
        nw4r::math::VEC3TransformNormal(pNormal, &mtx, pNormal);
    }

    return TRUE;
}

/**
 * @brief Converts a position in the space of the target to world space
 *
 * @param[out] pPos World position. Not set for type A
 */
void RPGolTarget::GetWorldPos(const RPGolVec3& rLocalPos, RPGolVec3* pPos) {
    if (mType != EType_A) {
        PSMTXMultVec(mMtx, rLocalPos, *pPos);
        *pPos += mpModel->GetPos();
    }
}
