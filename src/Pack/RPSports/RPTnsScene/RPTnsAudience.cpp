#include <Pack/RPSports/RPTnsScene/RPTnsAudience.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlModel.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <cmath>

//! Radius of the sphere around a Mii for the visibility check
static const f32 VIEW_RADIUS = 9.0f;

//! Largest angles of a head (degrees)
static const f32 HEAD_PITCH_MAX = 60.0f;
static const f32 HEAD_YAW_MAX = 90.0f;
//! Part of the way to the target angles that a head turns per frame
static const f32 HEAD_RATE = 0.1f;

//! Distance from the middle of the court to the Miis of each side
static const f32 PLACE_X = 102.0f;
//! Z position of the first Mii of each side
static const f32 PLACE_START_Z = -160.0f;

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }
    return x;
}

static inline f32 Dot(const nw4r::math::VEC3& rA, const nw4r::math::VEC3& rB) {
    return rA.x * rB.x + rA.y * rB.y + rA.z * rB.z;
}

static inline f32 RadToDeg(f32 rad) {
    return rad * RPUtlDirMath::RAD_TO_DEG;
}

static inline f32 AsinDeg(f32 x) {
    return RadToDeg(std::asin(x));
}

RPTnsAudienceItem::RPTnsAudienceItem() : mFlags(0), mpParent(NULL) {}

/**
 * @brief Creates the Mii, a random one from the database of the audience, and
 * its models
 */
void RPTnsAudienceItem::CreateModel() {
    RPSysKokeshiLocation location;
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(mpParent->GetMiddleDB());

    RPSysKokeshiGenInfo info;
    info.SetLocation(location);
    info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
    info.SetBodyType(0);
    info.SetResolution(RFLResolution_64);
    info.SetViewNum(2);

    mpKokeshi = new RPSysKokeshi(&info);
    mpHeadModel = new RPUtlModel();
    mpBodyModel = new RPUtlModel();
}

/**
 * @brief Starts the wait animation at a random frame
 */
inline void RPTnsAudienceItem::StartWait() {
    RPGrpModelAnm* pAnm = mpBodyModel->GetModel()->GetModelAnm();
    int numFrame = pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, EAnm_Wait);
    f32 rate = RPUtlRand::RandF();
    pAnm->Start(RPGrpModelAnm::Anm_Chr, EAnm_Wait, numFrame * rate);
}

/**
 * @brief Changes to the jump animation
 *
 * @details The random start frame comes from the length of the wait animation,
 * not from the length of the jump.
 */
inline void RPTnsAudienceItem::StartJump() {
    RPGrpModelAnm* pAnm = mpBodyModel->GetModel()->GetModelAnm();
    int numFrame = pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, EAnm_Wait);
    pAnm->StartBlend(RPGrpModelAnm::Anm_Chr, EAnm_Jump, 10.0f,
                     numFrame * RPUtlRand::RandF());
}

/**
 * @brief Loads the Mii and its animations, and starts the wait animation
 */
void RPTnsAudienceItem::LoadResource() {
    mpKokeshi->LoadResource();
    mpHeadModel->mpModel = mpKokeshi->GetHeadModel();
    mpBodyModel->mpModel = mpKokeshi->GetBodyModel();
    mpKokeshi->ApplyLightTexture(0);

    const char* names[EAnm_Max] = {"tns_A0_waitR", "tns_A0_jumpR"};

    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPUtlGameResourceMgr::instance()->GetFile(
            "G3D/tns_avatar_anim.brres",
            RPUtlGameResourceMgr::EArchive_GameCommon));

    RPGrpModelAnm* pAnm = mpBodyModel->GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, EAnm_Max);

    int i = EAnm_Max - 1;
    do {
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, i, handle, names[i]);
    } while (--i >= 0);

    pAnm = mpBodyModel->GetModel()->GetModelAnm();
    int numFrame = pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, EAnm_Wait);
    f32 rate = RPUtlRand::RandF();
    pAnm->Start(RPGrpModelAnm::Anm_Chr, EAnm_Wait, numFrame * rate);
}

/**
 * @brief Updates the visibility and the models
 */
void RPTnsAudienceItem::Calc() {
    nw4r::math::VEC3 pos = mpBodyModel->GetPos();
    pos.y += VIEW_RADIUS;

    RPTnsDrawManager* pDrawMgr = RPTnsMain::GetInstance()->GetDrawManager();
    RPTnsCameraManager* pCamera1 = pDrawMgr->GetCameraManager(1);
    RPTnsCameraManager* pCamera0 = pDrawMgr->GetCameraManager(0);

    if (pCamera0->IsVisible(&pos, VIEW_RADIUS) |
        pCamera1->IsVisible(&pos, VIEW_RADIUS)) {
        mIsVisible = TRUE;
    } else {
        mIsVisible = FALSE;
    }

    mpBodyModel->Calc();
    CalcHead();
    mpHeadModel->Calc();
}

/**
 * @brief Places the head on the body and turns it slowly to the ball or the
 * target
 *
 * @details Without a ball the Mii looks at the player who serves.
 */
void RPTnsAudienceItem::CalcHead() {
    EGG::Matrix34f mtx;
    mpKokeshi->GetHeadJointMtx(&mtx);

    nw4r::math::VEC3* pPos = &mpHeadModel->mPos;
    pPos->x = mtx._03;
    pPos->y = mtx._13;
    pPos->z = mtx._23;

    // The joint has its X axis up and its Y axis forward
    RPUtlDir* pDir = &mpHeadModel->mDir;
    RPUtlDir dir;
    dir.y.x = mtx._00;
    dir.y.y = mtx._10;
    dir.y.z = mtx._20;
    dir.z.x = mtx._01;
    dir.z.y = mtx._11;
    dir.z.z = mtx._21;
    dir.x.x = mtx._02;
    dir.x.y = mtx._12;
    dir.x.z = mtx._22;

    nw4r::math::VEC3 target;
    if (mFlags & EFlag_LookAtTarget) {
        target = mTarget;
    } else {
        RPTnsBall* pBall =
            RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
        if (pBall != NULL) {
            target = pBall->mViewPos;
        } else {
            int server = RPTnsMain::GetInstance()
                             ->GetSequenceManager()
                             ->mpRule->GetServer();
            target = RPTnsMain::GetInstance()
                         ->GetPlayerManager()
                         ->GetPlayer(server)
                         ->mPos;
        }
    }

    // Axes that point to the target
    RPUtlDir look;
    look.z.x = target.x - pPos->x;
    look.z.y = target.y - pPos->y;
    look.z.z = target.z - pPos->z;
    if (!RPUtlDirMath::Normalize(&look.z, look.z)) {
        look.z = RPUtlDirMath::VEC3_Z;
    }

    nw4r::math::VEC3Cross(&look.x, &dir.y, &look.z);
    if (!RPUtlDirMath::Normalize(&look.x, look.x)) {
        look.x = RPUtlDirMath::VEC3_X;
    }

    nw4r::math::VEC3Cross(&look.y, &look.z, &look.x);

    f32 up = Clamp(Dot(look.z, dir.y), -1.0f, 1.0f);

    // Direction to the target without the part along the up axis
    nw4r::math::VEC3 flat;
    flat.x = look.z.x - dir.y.x * up;
    flat.y = look.z.y - dir.y.y * up;
    flat.z = look.z.z - dir.y.z * up;
    if (!RPUtlDirMath::Normalize(&flat, flat)) {
        flat = RPUtlDirMath::VEC3_Z;
    }

    // asin only knows the angles in front of the body. For a target behind it,
    // the added angle puts the yaw at its limit
    f32 front = Dot(flat, dir.z);
    f32 yaw = AsinDeg(Clamp(Dot(flat, dir.x), -1.0f, 1.0f));
    if (front < 0.0f) {
        if (yaw >= 0.0f) {
            yaw += 90.0f;
        } else {
            yaw -= 90.0f;
        }
    }

    f32 pitch = Clamp(-AsinDeg(up), -HEAD_PITCH_MAX, HEAD_PITCH_MAX);
    yaw = Clamp(yaw, -HEAD_YAW_MAX, HEAD_YAW_MAX);

    mPitch += HEAD_RATE * (pitch - mPitch);
    mYaw += HEAD_RATE * (yaw - mYaw);

    // Turn the head and go back to the axes of the joint
    RPUtlDir out;
    nw4r::math::MTX34 rot;
    nw4r::math::MTX34RotXYZDeg(&rot, mPitch, mYaw, 0.0f);

    RPUtlDirMath::MultLocal(&out, dir, rot);
    pDir->x.x = out.y.x;
    pDir->x.y = out.y.y;
    pDir->x.z = out.y.z;
    pDir->y.x = out.z.x;
    pDir->y.y = out.z.y;
    pDir->y.z = out.z.z;
    pDir->z.x = out.x.x;
    pDir->z.y = out.x.y;
    pDir->z.z = out.x.z;
}

/**
 * @brief Goes back to the wait animation and looks straight ahead
 */
inline void RPTnsAudienceItem::Reset() {
    mPitch = 0.0f;
    mYaw = 0.0f;
    mIsVisible = FALSE;
    mFlags = 0;
    mTarget.x = RPUtlDirMath::VEC3_ZERO.x;
    mTarget.y = RPUtlDirMath::VEC3_ZERO.y;
    mTarget.z = RPUtlDirMath::VEC3_ZERO.z;
    StartWait();
}

inline void RPTnsAudienceItem::Entry() {
    if (mIsVisible) {
        mpBodyModel->Entry();
        mpHeadModel->Entry();
    }
}

/**
 * @brief Constructor
 * @details Creates the database and all the Miis of the audience.
 */
RPTnsAudience::RPTnsAudience() {
    RPSysMiddleDBGenInfo info;
    info.SetType(RFLMiddleDBType_HiddenNewer);
    info.SetNum(52);
    mpMiddleDB = new RPSysMiddleDB(&info);

    mpPool = new RPTnsObjPool<RPTnsAudienceItem>(ITEM_MAX);

    for (int i = 0; i < ITEM_MAX; i++) {
        mpPool->Get(i)->SetParent(this);
        mpPool->Get(i)->CreateModel();
    }
}

/**
 * @brief Loads all the Miis
 */
void RPTnsAudience::LoadResource() {
    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Empties the audience and gives every Mii a new random place
 *
 * @details SetRatio takes the Miis out of the pool in a fixed order. The places
 * are shuffled, so that a small audience stands at random places too.
 */
void RPTnsAudience::OnReset() {
    int i;
    int indices[ITEM_MAX];
    RPUtlDir dir;
    nw4r::math::VEC3 pos;

    mpPool->FreeAll();

    i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);

    int* pIndex = indices;
    i = ITEM_MAX - 1;
    do {
        *pIndex++ = i;
    } while (--i >= 0);

    // Shuffle the numbers of the Miis
    i = ITEM_MAX - 1;
    do {
        RPUtlRand::NextLcg();
        RPUtlRand::NextLfsr();
        int j = static_cast<int>(
                    (RPUtlRand::sLcgState ^ RPUtlRand::sLfsrState) >> 1) %
                i;
        int temp = indices[j];
        indices[j] = indices[i];
        indices[i] = temp;
    } while (--i >= 1);

    // One half of the Miis is on the side with positive X. All of them face the
    // court, and their places differ a little from a straight row
    f32 z = PLACE_START_Z;
    f32 step = 320.0f / 23.0f;
    i = ITEM_MAX - 1;
    do {
        RPTnsAudienceItem* pItem = mpPool->Get(indices[i]);

        pos.x = PLACE_X;
        pos.y = 0.0f;
        pos.z = z;
        pos.x += 2.0f * RPUtlRand::RandSignedF();
        pos.z += 3.0f * RPUtlRand::RandSignedF();

        dir.z.x = -1.0f;
        dir.z.y = 0.0f;
        dir.z.z = 0.0f;
        dir.x.x = 0.0f;
        dir.x.y = 0.0f;
        dir.x.z = 1.0f;
        dir.y = RPUtlDirMath::VEC3_Y;

        pItem->GetBodyModel()->mPos = pos;
        pItem->GetBodyModel()->mDir = dir;

        z += step;
    } while (--i >= ITEM_MAX / 2);

    // The other half is on the opposite side
    z = PLACE_START_Z;
    do {
        RPTnsAudienceItem* pItem = mpPool->Get(indices[i]);

        pos.x = -PLACE_X;
        pos.y = 0.0f;
        pos.z = z;
        pos.x += 2.0f * RPUtlRand::RandSignedF();
        pos.z += 3.0f * RPUtlRand::RandSignedF();

        dir.z.x = 1.0f;
        dir.z.y = 0.0f;
        dir.z.z = 0.0f;
        dir.x.x = 0.0f;
        dir.x.y = 0.0f;
        dir.x.z = -1.0f;
        dir.y = RPUtlDirMath::VEC3_Y;

        pItem->GetBodyModel()->mPos = pos;
        pItem->GetBodyModel()->mDir = dir;

        z += step;
    } while (--i >= 0);
}

/**
 * @brief Adds Miis to the audience
 *
 * @param ratio Size of the audience, from 0 (5 Miis) to 1 (all 48)
 */
void RPTnsAudience::SetRatio(f32 ratio) {
    ratio = Clamp(ratio, 0.0f, 1.0f);

    int num = static_cast<int>(43.0f * ratio) + 5;
    while (--num >= 0) {
        mpPool->Alloc();
    }
}

/**
 * @brief Updates the Miis in the audience
 */
void RPTnsAudience::Calc() {
    RPTnsAudienceItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Calc();
    }
}

/**
 * @brief Submits the models of the visible Miis for drawing
 */
void RPTnsAudience::CalcModel() {
    RPTnsAudienceItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Entry();
    }
}

/**
 * @brief Makes the audience jump and look at the target of Watch
 */
void RPTnsAudience::Cheer() {
    RPTnsAudienceItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->StartJump();
    }

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->LookAtTarget();
    }
}

/**
 * @brief Makes the audience stand still and look at the ball
 */
void RPTnsAudience::Settle() {
    RPTnsAudienceItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->StartWait();
    }

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->ClearFlags();
    }
}

/**
 * @brief Sets the position that the audience looks at while it cheers
 */
void RPTnsAudience::Watch(const nw4r::math::VEC3* pTarget) {
    RPTnsAudienceItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->SetTarget(pTarget);
    }
}
