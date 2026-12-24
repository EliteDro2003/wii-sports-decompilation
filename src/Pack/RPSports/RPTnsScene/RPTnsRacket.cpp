#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRacket.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsVecRange.h>
#include <Pack/RPUtility/RPUtlCollisionChecker.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <revolution/MTX.h>

//! Radius of the sphere around the head, for the collision
static const f32 HEAD_RADIUS = 2.7f;
//! Distance between two tests on the way to the head
static const f32 STEP_LENGTH = 2.0f;

const nw4r::math::VEC3 RPTnsRacket::sHeadOffset(0.0f, 9.0f, 0.0f);

RPTnsRacket::~RPTnsRacket() {}

RPTnsRacket::RPTnsRacket() {
    mpShadowModel = new RPUtlModel();
    mpColorModel = new RPUtlModel();
    mIsColor = FALSE;
}

/**
 * @brief Loads the three models
 */
void RPTnsRacket::LoadResource() {
    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();

    u16 handle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pGameResMgr->GetFile("G3D/tns_racket.brres",
                             RPUtlGameResourceMgr::EArchive_GameCommon));
    Construct(handle, "tns_racket", 2, -1, 0, 3);

    // The frame of the animation is the racket's color. RPTnsAvatar sets it
    RPGrpModelAnm* pAnm = GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexPat, 1);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexPat, 0, handle,
                            "tns_racket");
    pAnm->Start(RPGrpModelAnm::Anm_TexPat, 0);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);
    pAnm->SetFrame(RPGrpModelAnm::Anm_TexPat, 0, 2.0f);

    mpShadowModel->Construct(
        pModelResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            pGameResMgr->GetFile("G3D/tns_r_shadow.brres",
                                 RPUtlGameResourceMgr::EArchive_GameCommon)),
        "tns_r_shadow", 2, -1, 0, 0);
    mpShadowModel->GetModel()->CreateBoundingInfo(
        RPGrpModel::BoundOption_Sphere);

    mpColorModel->Construct(
        pModelResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            pGameResMgr->GetFile("G3D/tns_r_color.brres",
                                 RPUtlGameResourceMgr::EArchive_GameCommon)),
        "tns_r_color", 2, -1, 0, 0x100);
}

/**
 * @brief Updates the models, and keeps the head out of the ground and the net
 *
 * @details A replay skips the collision, because its poses are recorded after
 * it.
 *
 * @param pBasePos Point in the player's body, where the test starts
 */
void RPTnsRacket::Calc(const nw4r::math::VEC3* pBasePos) {
    if (RPTnsMain::GetInstance()->GetReplay()->GetState() !=
        RPUtlMotionRecorder::STATE_PLAY) {
        nw4r::math::VEC3 offset;
        RPUtlDirMath::LocalToWorld(&offset, mDir, sHeadOffset);

        mHeadPos.x = mPos.x + offset.x;
        mHeadPos.y = mPos.y + offset.y;
        mHeadPos.z = mPos.z + offset.z;

        // Move from the base to the head and stop at the first obstacle
        nw4r::math::VEC3 step;
        step.x = mHeadPos.x - pBasePos->x;
        step.y = mHeadPos.y - pBasePos->y;
        step.z = mHeadPos.z - pBasePos->z;

        f32 length = PSVECMag(step);
        if (length == 0.0f) {
            step.x = RPUtlDirMath::VEC3_ZERO.x;
            step.y = RPUtlDirMath::VEC3_ZERO.y;
            step.z = RPUtlDirMath::VEC3_ZERO.z;
        } else {
            f32 scale = STEP_LENGTH / length;
            step.x *= scale;
            step.y *= scale;
            step.z *= scale;
        }

        f32 dist = 0.0f;
        RPTnsObjManager* pObjManager =
            RPTnsMain::GetInstance()->GetObjManager();
        RPTnsNet* pNet = pObjManager->mpNets[0];
        RPUtlCollisionChecker* pCollision =
            pObjManager->mpField->GetCollision();
        nw4r::math::VEC3 pos = *pBasePos;

        do {
            if (dist + STEP_LENGTH >= length) {
                pos.x = mHeadPos.x;
                pos.y = mHeadPos.y;
                pos.z = mHeadPos.z;
                dist = length;
            } else {
                pos.x += step.x;
                pos.y += step.y;
                pos.z += step.z;
                dist += STEP_LENGTH;
            }

            RPTnsVecRange range;
            BOOL isHit = FALSE;

            // Ground and walls of the field
            if (pCollision->SetSphere(&pos, HEAD_RADIUS)) {
                RPUtlCollisionChecker::Hit hit;
                while (pCollision->Next(&hit)) {
                    nw4r::math::VEC3 push;
                    push.x = hit.normal.x * hit.depth;
                    push.y = hit.normal.y * hit.depth;
                    push.z = hit.normal.z * hit.depth;
                    range.Add(push);
                    isHit = TRUE;
                }
            }

            // Net in the middle of the court
            if (pNet != NULL) {
                nw4r::math::VEC3 normal;
                f32 depth;
                if (pNet->CollideNet(&pos, HEAD_RADIUS, &normal, &depth)) {
                    nw4r::math::VEC3 push;
                    push.x = normal.x * depth;
                    push.y = normal.y * depth;
                    push.z = normal.z * depth;
                    range.Add(push);
                    isHit = TRUE;
                }
            }

            // Push the head out, and move the racket with it
            if (isHit) {
                pos.x += range.min.x + range.max.x;
                pos.y += range.min.y + range.max.y;
                pos.z += range.min.z + range.max.z;
                mPos.x = pos.x - offset.x;
                mPos.y = pos.y - offset.y;
                mPos.z = pos.z - offset.z;
                break;
            }
        } while (dist < length);
    }

    RPUtlModel::Calc();

    // The other models follow the first one
    const nw4r::math::MTX34* pMtx = GetModel()->GetWorldMtxPtr(0);
    RPUtlDirMath::FromMtx(&mpShadowModel->mPos, &mpShadowModel->mDir, *pMtx);
    mpShadowModel->Calc();
    RPUtlDirMath::FromMtx(&mpColorModel->mPos, &mpColorModel->mDir, *pMtx);
    mpColorModel->Calc();
}

void RPTnsRacket::Entry() {
    if (mIsColor) {
        mpColorModel->Entry();
    } else {
        RPUtlModel::Entry();
    }
}
