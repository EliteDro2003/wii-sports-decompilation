#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>
#include <Pack/RPUtility/RPUtlCollisionChecker.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlModel.h>

// TODO: use RPTnsBall.h
class RPTnsBall {
public:
    BOOL Collide(const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);
    void PlaySound(u32 id, int view);

    const nw4r::math::VEC3& GetPos() const {
        return mPos;
    }

public:
    char unk0[0x8];
    nw4r::math::VEC3 mPos; // at 0x8
    char unk14[0x1B8 - 0x14];
    nw4r::math::VEC3 mVelocity; // at 0x1B8
    char unk1C4[0x1E4 - 0x1C4];
    u32 mHitFlags; // at 0x1E4
    u32 unk1E8;    // at 0x1E8
};

/**
 * @brief Surface types in the collision file
 */
enum ESurface {
    ESurface_None,
    ESurface_Court,
    ESurface_Ground,
    ESurface_Wall,

    ESurface_Max
};

/**
 * @brief Smallest and largest value
 */
struct Range {
    f32 min; // at 0x0
    f32 max; // at 0x4

    Range() {
        min = 0.0f;
        max = 0.0f;
    }

    void Add(f32 value) {
        if (value < min) {
            min = value;
        } else if (value > max) {
            max = value;
        }
    }

    f32 GetSum() const {
        return min + max;
    }
};

/**
 * @brief Smallest and largest value of each axis
 */
struct VecRange {
    nw4r::math::VEC3 min; // at 0x0
    nw4r::math::VEC3 max; // at 0xC

    VecRange() {
        min.x = min.y = min.z = 0.0f;
        max.x = max.y = max.z = 0.0f;
    }

    void Add(const nw4r::math::VEC3& rVec) {
        if (rVec.x < min.x) {
            min.x = rVec.x;
        } else if (rVec.x > max.x) {
            max.x = rVec.x;
        }

        if (rVec.y < min.y) {
            min.y = rVec.y;
        } else if (rVec.y > max.y) {
            max.y = rVec.y;
        }

        if (rVec.z < min.z) {
            min.z = rVec.z;
        } else if (rVec.z > max.z) {
            max.z = rVec.z;
        }
    }
};

static const f32 sBallBounce[ESurface_Max] = {0.0f, 0.75f, 0.5f, 0.5f};
static const f32 sPlayerBounce[ESurface_Max] = {0.0f, 0.3f, 0.1f, 0.1f};
static const f32 sBallFriction[ESurface_Max] = {0.2f, 0.2f, 0.2f, 0.2f};

static inline bool IsPositive(f32 x) {
    return x >= 0.0f;
}

RPTnsField::~RPTnsField() {}

RPTnsField::RPTnsField() {
    mpModel = new RPUtlModel();
    mpCollision = new RPUtlCollisionChecker();
}

void RPTnsField::LoadResource() {
    switch (RPTnsConfig::GetInstance()->GetFieldType()) {
    case RPTnsConfig::EFieldType_Training:
        mType = RPTnsConfig::EFieldType_Training;
        break;
    case RPTnsConfig::EFieldType_Stadium:
        mType = RPTnsConfig::EFieldType_Stadium;
        break;
    }

    const char* pResName;
    const char* pKclName;
    const char* pModelName;
    const char* pAnmName1;
    const char* pAnmName2;

    if (mType == RPTnsConfig::EFieldType_Stadium) {
        pResName = "G3D/tns_Field_a.brres";
        pKclName = "tns_Field_a.kcl";
        pModelName = "tns_Field_a";
        pAnmName1 = "tns_C1";
        pAnmName2 = "tns_C2";
    } else {
        pResName = "G3D/tns_Field_b.brres";
        pKclName = "tns_Field_b.kcl";
        pModelName = "tns_Field_b";
        pAnmName1 = "tns_C1";
        pAnmName2 = "tns_C2";
    }

    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();

    u16 handle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pGameResMgr->GetFile(pResName,
                             RPUtlGameResourceMgr::EArchive_GameStage));

    mpModel->Construct(handle, pModelName, 2, -1, 0, 0);
    mpModel->GetModel()->SetUnk4(7);

    RPGrpModelAnm* pAnm = mpModel->GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 0, handle, pAnmName1);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 0);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 1, handle, pAnmName2);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 1);

    mpCollision->Init(static_cast<RPUtlKclHeader*>(pGameResMgr->GetFile(
        pKclName, RPUtlGameResourceMgr::EArchive_GameStage)));
}

void RPTnsField::OnReset() {}

void RPTnsField::PreCalc() {}

void RPTnsField::Calc() {}

void RPTnsField::CalcModel() {
    mpModel->Calc();
    mpModel->Entry();
}

void RPTnsField::CollideBall(RPTnsBall* pBall, int isReal) {
    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mRadius;
    const nw4r::math::VEC3& rBallPos = pBall->GetPos();

    if (!mpCollision->SetSphere(&rBallPos, radius)) {
        return;
    }

    RPUtlCollisionChecker::Hit hit;
    VecRange normals;
    Range speeds;
    BOOL isHit = FALSE;

    while (mpCollision->Next(&hit)) {
        if (pBall->Collide(&hit.normal, hit.depth, sBallFriction[hit.attribute],
                           sBallBounce[hit.attribute])) {
            isHit = TRUE;
            normals.Add(hit.normal);
            speeds.Add(-pBall->mVelocity.x * hit.normal.x -
                       pBall->mVelocity.y * hit.normal.y -
                       pBall->mVelocity.z * hit.normal.z);
        }
    }

    if (!isHit) {
        return;
    }

    nw4r::math::VEC3 normal = RPUtlDirMath::VEC3_ZERO;
    f32 speed = 0.0f;

    normal.x += normals.min.x + normals.max.x;
    normal.y += normals.min.y + normals.max.y;
    normal.z += normals.min.z + normals.max.z;
    speed += speeds.GetSum();

    if (isReal) {
        nw4r::math::VEC3 pos;
        pos.x = rBallPos.x - normal.x * radius;
        pos.y = rBallPos.y - normal.y * radius;
        pos.z = rBallPos.z - normal.z * radius;

        int view = !IsPositive(pos.z);

        switch (hit.attribute) {
        case ESurface_Court:
            if (speed > 0.01f) {
                pBall->PlaySound(25, view);
            }
            break;
        case ESurface_Ground:
            if (speed > 0.01f) {
                pBall->PlaySound(26, view);
            }
            break;
        case ESurface_Wall:
            if (speed > 0.01f) {
                pBall->PlaySound(33, view);
            }
            break;
        }
    }

    switch (hit.attribute) {
    case ESurface_Court:
        pBall->mHitFlags |= 1 << 2;
        pBall->unk1E8 |= 1 << 2;
        break;
    case ESurface_Ground:
        pBall->mHitFlags |= 1 << 3;
        pBall->unk1E8 |= 1 << 3;
        break;
    case ESurface_Wall:
        pBall->mHitFlags |= 1 << 6;
        pBall->unk1E8 |= 1 << 6;
        break;
    }
}

void RPTnsField::CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                               const nw4r::math::VEC3* pPos, int part,
                               void* /* pArg */, f32 radius) {
    if (!mpCollision->SetSphere(pPos, radius)) {
        return;
    }

    RPUtlCollisionChecker::Hit hit;
    while (mpCollision->Next(&hit)) {
        pMove->Collide(&hit.normal, part, hit.depth, 0.01f,
                       sPlayerBounce[hit.attribute]);
    }
}

BOOL RPTnsField::IsNearSideWall(const nw4r::math::VEC3* pPos) const {
    if (mType != RPTnsConfig::EFieldType_Stadium) {
        return FALSE;
    }

    if (pPos->z >= 220.0f) {
        return FALSE;
    }
    if (pPos->z <= -220.0f) {
        return FALSE;
    }
    if (pPos->y <= 0.0f) {
        return FALSE;
    }
    if (pPos->y >= 9.0f) {
        return FALSE;
    }
    if (pPos->x >= 119.0f) {
        return FALSE;
    }
    if (pPos->x <= -119.0f) {
        return FALSE;
    }
    if (pPos->x >= -95.0f && pPos->x <= 95.0f) {
        return FALSE;
    }

    return TRUE;
}
