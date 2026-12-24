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

//! Points of every ring, from the inside
static const int sRingScores[RPGolTarget::EType_Max][RING_NUM] = {
    {100, 50, 25, 10},
    {50, 25, 10, 0},
    {75, 50, 25, 0},
    {10, 0, 0, 0},
};

//! Height of the targets
static f32 sHeight = RPGolUtlUnit::FromYard(2.0f);
//! Radius of every ring
static f32 sRingRadii[RING_NUM] = {
    RPGolUtlUnit::FromYard(5.0f),
    RPGolUtlUnit::FromYard(15.0f),
    RPGolUtlUnit::FromYard(25.0f),
    RPGolUtlUnit::FromYard(35.0f),
};

RPGolTarget::RPGolTarget() {
    mpModel = new RPGolModel();
    mpSubModel = new RPGolModel();
    mpWater = NULL;
    mpWave = NULL;
    mpSubWave = NULL;
}

void RPGolTarget::Create(RPGolModel::Placement* pPlacement, int unused,
                         int type) {
    mHandle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    const char* pName =
        RPGolString::GetInstance()->Format("glf_mato_%c", sTypeLetters[type]);
    const char* pWaterName =
        RPGolString::GetInstance()->Format("glf_matoWATER_%c", sTypeLetters[type]);
    const char* pWaveName =
        RPGolString::GetInstance()->Format("glf_matoWAVE_%c", sTypeLetters[type]);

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

    mpSubModel->Construct(pPlacement, unused, mHandle, pName, 0, 1, 1, 0, 0);
    if (type != EType_A) {
        mpSubModel->RegistAnim(mHandle, RPGrpModelAnm::Anm_Chr, pName, true);
    } else {
        mpSubModel->GetPos() =
            mpSubModel->GetPos() + RPGolVec3(0.0f, 100.0f, 0.0f);
        mpSubModel->UpdateMtx();
    }

    if (type != EType_A) {
        mpSubWave = new RPGolModel();
        mpSubWave->Construct(pPlacement, unused, mHandle, pWaveName, 0, 1, 1, 0,
                             0);
        mpSubWave->RegistAnim(mHandle, RPGrpModelAnm::Anm_TexSrt, pWaveName,
                              true);
    }

    mType = type;
}

void RPGolTarget::CalcModel(BOOL mainOnly) {
    mpModel->Calc();
    if (!mainOnly) {
        mpSubModel->Calc();
    }

    if (mType != EType_A) {
        mpWave->Calc();
        if (!mainOnly) {
            mpSubWave->Calc();
        }

        mpWater->Calc();
    }
}

void RPGolTarget::Calc() {
    if (mType == EType_A) {
        return;
    }

    mpModel->UpdateFrame();
    mpWave->UpdateFrame();
    mpWater->UpdateFrame();
    mpSubModel->UpdateFrame();
    mpSubWave->UpdateFrame();

    f32 frame = mpModel->GetModel()->GetModelAnm()->GetFrame(
        RPGrpModelAnm::Anm_Chr, 0);

    RPGrpModelResManager::GetCurrent()->GetResultTransform(
        mHandle, sMoveAnmNames[mType], 0, frame,
        reinterpret_cast<EGG::Matrix34f*>(&mMtx), NULL, NULL, NULL);
}

const RPGolVec3& RPGolTarget::GetPos() const {
    return mpModel->GetPos();
}

BOOL RPGolTarget::TestHit(const RPGolVec3& rPos, f32 radius, RPGolVec3* pNormal,
                          f32* pDepth, int* pScore, RPGolVec3* pLocalPos) {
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

void RPGolTarget::GetWorldPos(const RPGolVec3& rLocalPos, RPGolVec3* pPos) {
    if (mType != EType_A) {
        PSMTXMultVec(mMtx, rLocalPos, *pPos);
        *pPos += mpModel->GetPos();
    }
}
