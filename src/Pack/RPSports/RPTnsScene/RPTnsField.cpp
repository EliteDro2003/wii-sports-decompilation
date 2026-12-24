#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsVecRange.h>
#include <Pack/RPUtility/RPUtlCollisionChecker.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlModel.h>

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

//! Part of the speed of the ball that comes back from each surface
static const f32 sBallBounce[ESurface_Max] = {0.0f, 0.75f, 0.5f, 0.5f};
//! Part of the speed of a player that comes back from each surface
static const f32 sPlayerBounce[ESurface_Max] = {0.0f, 0.3f, 0.1f, 0.1f};
//! Largest friction of the ball on each surface, as a part of its speed into
//! the surface
static const f32 sBallFriction[ESurface_Max] = {0.2f, 0.2f, 0.2f, 0.2f};

//! Sounds of the ball on each surface, see rp_Tns_sound.h
static const u32 SOUND_COURT = 25;  // SE_TR_BALL_BOUND
static const u32 SOUND_GROUND = 26; // SE_TR_WALLHIT
static const u32 SOUND_WALL = 33;   // SE_TR_HitNetPole

//! The ball makes no sound below this speed into the surface
static const f32 SOUND_SPEED_MIN = 0.01f;

/**
 * @brief Plays the sound of the ball hitting a surface
 *
 * @param pBall Ball
 * @param attribute Surface, see ESurface
 * @param speed Speed of the ball into the surface
 * @param rPos Position of the contact. It decides which view hears the sound
 */
static inline void PlayHitSound(RPTnsBall* pBall, int attribute, f32 speed,
                                const nw4r::math::VEC3& rPos) {
    int view = rPos.z >= 0.0f ? 0 : 1;
    switch (attribute) {
    case ESurface_Court:
        if (speed > SOUND_SPEED_MIN) {
            pBall->PlaySound(SOUND_COURT, view);
        }
        break;
    case ESurface_Ground:
        if (speed > SOUND_SPEED_MIN) {
            pBall->PlaySound(SOUND_GROUND, view);
        }
        break;
    case ESurface_Wall:
        if (speed > SOUND_SPEED_MIN) {
            pBall->PlaySound(SOUND_WALL, view);
        }
        break;
    }
}

RPTnsField::~RPTnsField() {}

RPTnsField::RPTnsField() {
    mpModel = new RPUtlModel();
    mpCollision = new RPUtlCollisionChecker();
}

/**
 * @brief Loads the model and the collision of the court that the game uses
 */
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
    // Translucent draw priority
    mpModel->GetModel()->SetPriorityXlu(7);

    // Two texture animations. What they move is unknown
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

/**
 * @brief Bounces a ball off the ground and the walls
 *
 * @param pBall Ball
 * @param isReal Whether this is not a prediction. A prediction makes no sound
 */
void RPTnsField::CollideBall(RPTnsBall* pBall, int isReal) {
    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mSize.radius;
    const nw4r::math::VEC3& rBallPos = pBall->GetPos();

    if (!mpCollision->SetSphere(&rBallPos, radius)) {
        return;
    }

    RPUtlCollisionChecker::Hit hit;
    RPTnsVecRange normals;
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

    // Mix the surfaces: opposite directions cancel each other out, and equal
    // ones count once
    nw4r::math::VEC3 normal = RPUtlDirMath::VEC3_ZERO;
    f32 speed = 0.0f;

    normal.x += normals.min.x + normals.max.x;
    normal.y += normals.min.y + normals.max.y;
    normal.z += normals.min.z + normals.max.z;
    speed += speeds.GetSum();

    // The attribute is the one of the last surface that was found
    if (isReal) {
        nw4r::math::VEC3 pos;
        pos.x = rBallPos.x - normal.x * radius;
        pos.y = rBallPos.y - normal.y * radius;
        pos.z = rBallPos.z - normal.z * radius;

        PlayHitSound(pBall, hit.attribute, speed, pos);
    }

    switch (hit.attribute) {
    case ESurface_Court:
        pBall->AddHit(RPTnsBall::EHit_Court);
        break;
    case ESurface_Ground:
        pBall->AddHit(RPTnsBall::EHit_OtherGround);
        break;
    case ESurface_Wall:
        pBall->AddHit(RPTnsBall::EHit_Other);
        break;
    }
}

/**
 * @brief Pushes a part of a player out of the ground and the walls
 */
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

/**
 * @brief Tests whether a point is close to the ground, far to the side of the
 * stadium court
 * @details A swing cannot hit a ball there (see RPTnsSwing::IsHit). Most likely
 * the side walls of the stadium are in the way (guess). The training court has
 * no such area.
 *
 * @param pPos Position in the world
 */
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
