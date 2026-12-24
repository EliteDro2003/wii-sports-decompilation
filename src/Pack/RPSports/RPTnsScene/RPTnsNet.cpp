#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlModel.h>

#include <revolution/MTX.h>

//! X position of the posts, which is half of the width of the net
static const f32 POST_POS_X = 63.95f;
//! Half of the height of a post
static const f32 POST_HALF_HEIGHT = 5.4f;
//! Radius of a post
static const f32 POST_RADIUS = 1.0f;

//! Sounds of a ball that hits a post (SE_TR_HitNetPole) or the net
//! (SE_TR_NETHIT)
static const u32 SOUND_POST = 33;
static const u32 SOUND_NET = 27;

RPTnsNet::~RPTnsNet() {}

/**
 * @brief Constructor
 *
 * @param idx Court of the net: 0 for the middle one, 1 for the one on the left
 * (-X), 2 for the one on the right
 */
RPTnsNet::RPTnsNet(int idx) : mpModel(NULL) {
    switch (idx) {
    case 0:
        mPosX = 0.0f;
        break;
    case 1:
        mPosX = -180.0f;
        break;
    case 2:
        mPosX = 180.0f;
        break;
    }
}

/**
 * @brief Loads the model of the net, which uses textures of the field, and its
 * animations
 */
void RPTnsNet::LoadResource() {
    const char* pFieldName;

    switch (RPTnsConfig::GetInstance()->GetFieldType()) {
    case RPTnsConfig::EFieldType_Training:
        mType = RPTnsConfig::EFieldType_Training;
        pFieldName = "G3D/tns_Field_b.brres";
        break;
    case RPTnsConfig::EFieldType_Stadium:
        pFieldName = "G3D/tns_Field_a.brres";
        mType = RPTnsConfig::EFieldType_Stadium;
        break;
    }

    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();

    // Load the field first for its textures
    pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pGameResMgr->GetFile(pFieldName,
                             RPUtlGameResourceMgr::EArchive_GameStage));

    u16 handle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pGameResMgr->GetFile("G3D/tns_net_a.brres",
                             RPUtlGameResourceMgr::EArchive_GameStage));

    mpModel = new RPUtlModel();
    mpModel->Construct(handle, "tns_net_a", 2, -1, 0, 0);
    mpModel->mPos.x = mPosX;

    RPGrpModelAnm* pAnm = mpModel->GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, EAnm_Max);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, EAnm_Back, handle,
                            "tns_net_a_back");
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, EAnm_Front, handle,
                            "tns_net_a_front");
}

void RPTnsNet::Calc() {
    mpModel->Calc();
}

void RPTnsNet::CalcModel() {
    mpModel->Entry();
}

/**
 * @brief Bounces a ball off the posts or the net
 *
 * @details A serve flies through until it is returned. The posts only stop a
 * ball on the training court. They make a ball bounce more than the net does.
 *
 * @param isReal FALSE when the path of the ball is only simulated. The net then
 * makes no sound and does not move
 */
void RPTnsNet::CollideBall(RPTnsBall* pBall, int isReal) {
    if (pBall->mState == RPTnsBall::EState_Serve) {
        return;
    }

    nw4r::math::VEC3 pos = pBall->mPos;
    pos.x -= mPosX;

    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mSize.radius;
    nw4r::math::VEC3 normal;
    f32 depth;

    if (mType != RPTnsConfig::EFieldType_Stadium) {
        nw4r::math::VEC3 postPos;
        postPos.y = POST_HALF_HEIGHT;
        postPos.z = 0.0f;

        postPos.x = POST_POS_X;
        BOOL isHit = CollidePost(&postPos, &pos, radius, &normal, &depth);
        postPos.x = -POST_POS_X;
        isHit |= CollidePost(&postPos, &pos, radius, &normal, &depth);

        if (isHit && pBall->Collide(&normal, depth, 0.2f, 0.5f)) {
            pBall->AddHit(RPTnsBall::EHit_Other);
            if (isReal) {
                pBall->PlaySound(SOUND_POST, pos.z >= 0.0f ? 0 : 1);
            }
            return;
        }
    }

    int part = CollideNet(&pos, radius, &normal, &depth);
    if (part == EPart_None) {
        return;
    }

    f32 bounce;
    f32 friction;
    if (part == EPart_Top) {
        bounce = 0.05f;
        friction = 0.2f;
    } else {
        bounce = 0.3f;
        friction = 0.2f;
    }

    if (!pBall->Collide(&normal, depth, friction, bounce)) {
        return;
    }

    pBall->AddHit(RPTnsBall::EHit_Net);

    // Not again while the ball stays at the net
    if (isReal && (pBall->mFlags & RPTnsBall::EFlag_InAir)) {
        BOOL isNear = pBall->mpPlayer->GetCourtEnd() == 0;
        int end = !isNear;
        pBall->PlaySound(SOUND_NET, end);
        StartAnm(end, 1.0f);

        // The replay starts the animation again. The sign of the Z position is
        // the end
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        if (end == 0) {
            mtx._23 = 1.0f;
        } else {
            mtx._23 = -1.0f;
        }
        RPTnsMain::GetInstance()->GetReplay()->AddKey(
            RPTnsReplay::EKey_Net, mtx, reinterpret_cast<u32>(this));
    }
}

/**
 * @brief Moves the net like a ball hit it
 *
 * @param end End of the court that the ball came from (0 near, 1 far)
 * @param rate Speed of the animation
 */
void RPTnsNet::StartAnm(int end, f32 rate) {
    RPGrpModelAnm* pAnm = mpModel->GetModel()->GetModelAnm();

    if (end == 0) {
        pAnm->Start(RPGrpModelAnm::Anm_Chr, EAnm_Front);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, EAnm_Front, rate);
    } else {
        pAnm->Start(RPGrpModelAnm::Anm_Chr, EAnm_Back);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, EAnm_Back, rate);
    }
}

/**
 * @brief Tests a sphere against the net, without the posts
 *
 * @param pPos Position of the sphere, relative to the ground below the middle
 * of the net
 * @param radius Radius of the sphere
 * @param[out] pNormal Direction from the net to the sphere
 * @param[out] pDepth How deep the sphere is in the net. Unset when it is not
 * close to the net
 * @return EPart
 */
int RPTnsNet::CollideNet(const nw4r::math::VEC3* pPos, f32 radius,
                         nw4r::math::VEC3* pNormal, f32* pDepth) const {
    f32 width = POST_POS_X;
    const f32 centerHeight = 9.15f;
    const f32 sideHeight = 10.7f;

    if (pPos->x >= width + radius) {
        return EPart_None;
    }
    if (pPos->x <= -width - radius) {
        return EPart_None;
    }
    if (pPos->y >= sideHeight + radius) {
        return EPart_None;
    }
    if (pPos->z >= radius) {
        return EPart_None;
    }
    if (pPos->z <= -radius) {
        return EPart_None;
    }

    // The net is lower in the middle
    f32 height = centerHeight + (sideHeight - centerHeight) *
                                    nw4r::math::FAbs(pPos->x) / width;
    f32 y = pPos->y - height;

    if (y > 0.0f) {
        f32 dist = nw4r::math::FSqrt(y * y + pPos->z * pPos->z);
        *pDepth = radius - dist;
        if (*pDepth <= 0.0f) {
            return EPart_None;
        }

        if (dist == 0.0f) {
            pNormal->x = RPUtlDirMath::VEC3_Y.x;
            pNormal->y = RPUtlDirMath::VEC3_Y.y;
            pNormal->z = RPUtlDirMath::VEC3_Y.z;
        } else {
            f32 scale = 1.0f / dist;
            pNormal->x = 0.0f;
            pNormal->y = y * scale;
            pNormal->z = pPos->z * scale;
        }
        return EPart_Top;
    }

    if (pPos->z >= 0.0f) {
        *pDepth = radius - pPos->z;
        pNormal->x = pNormal->y = 0.0f;
        pNormal->z = 1.0f;
    } else {
        *pDepth = radius + pPos->z;
        pNormal->x = pNormal->y = 0.0f;
        pNormal->z = -1.0f;
    }
    return EPart_Side;
}

/**
 * @brief Tests a sphere against one of the posts
 *
 * @details A post is an upright cylinder. It has no lower end here, and its
 * normal is always horizontal, also for a sphere on top of it.
 *
 * @param pPostPos Center of the post
 * @param pPos Position of the sphere
 * @param radius Radius of the sphere
 * @param[out] pNormal Direction from the post to the sphere. Only set when they
 * touch
 * @param[out] pDepth How deep the sphere is in the post. Only set when they
 * touch
 * @return Whether they touch
 */
BOOL RPTnsNet::CollidePost(const nw4r::math::VEC3* pPostPos,
                           const nw4r::math::VEC3* pPos, f32 radius,
                           nw4r::math::VEC3* pNormal, f32* pDepth) const {
    nw4r::math::VEC3 dist;
    dist.x = pPos->x - pPostPos->x;
    dist.y = pPos->y - pPostPos->y;
    dist.z = pPos->z - pPostPos->z;

    if (dist.y >= POST_HALF_HEIGHT + radius) {
        return FALSE;
    }

    f32 length = nw4r::math::FSqrt(dist.x * dist.x + dist.z * dist.z);
    if (length >= POST_RADIUS + radius) {
        return FALSE;
    }

    pNormal->x = dist.x;
    pNormal->y = 0.0f;
    pNormal->z = dist.z;
    if (!RPUtlDirMath::Normalize(pNormal, *pNormal)) {
        pNormal->x = RPUtlDirMath::VEC3_Z.x;
        pNormal->y = RPUtlDirMath::VEC3_Z.y;
        pNormal->z = RPUtlDirMath::VEC3_Z.z;
    }

    *pDepth = POST_RADIUS + radius - length;
    return TRUE;
}
