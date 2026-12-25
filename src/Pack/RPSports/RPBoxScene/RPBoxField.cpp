#include <Pack/RPSports/RPBoxScene/RPBoxField.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpCaptureTexture.h>
#include <Pack/RPGraphics/RPGrpDrawPathBloom.h>
#include <Pack/RPGraphics/RPGrpDrawPathLightMap.h>
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpFogManager.h>
#include <Pack/RPGraphics/RPGrpLightManager.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelRecord.h>
#include <Pack/RPGraphics/RPGrpModelScene.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpTexture.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

// NOTE: The names of the tables, helpers and local classes are guesses.

//! Force of the ropes per distance between two neighbor nodes
static const nw4r::math::_VEC3 ROPE_SPRING = {1.0f, 1.0f, 1.0f};
//! Part of the speed that the ropes keep in each step
static const nw4r::math::_VEC3 ROPE_DAMP = {0.98f, 0.98f, 0.98f};

//! Height of the joints of the ropes at rest. The floor of the ring is at 0
static const f32 ROPE_HEIGHT = 8.5f;
//! Distance of the corners from the center along the X and Z axes
static const f32 CORNER_DISTANCE = 35.0f;

//! Frames that the big screen shows the live picture
static const f32 CAPTURE_LENGTH = 1200.0f;
//! Frames of one movie of the big screen
static const f32 MOVIE_LENGTH = 800.0f;

//! Hit flag of a leg that touches the floor, the same as in RPBoxLeg.cpp
static const u32 HIT_FLOOR = 1 << 12;

//! Side of each corner along the X and Z axes
static const f32 CORNER_SIGNS[RPBoxField::CORNER_MAX][2] = {
    {-1.0f, 1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, -1.0f}};

/**
 * @brief Gets a point on a wall of the gym, the last one is the ceiling
 */
static inline nw4r::math::VEC3 GetWallPos(int i) {
    const nw4r::math::_VEC3 pos[RPBoxField::WALL_MAX] = {{-132.0f, 0.0f, 0.0f},
                                                         {0.0f, 0.0f, -110.0f},
                                                         {132.0f, 0.0f, 0.0f},
                                                         {0.0f, 0.0f, 14.0f},
                                                         {0.0f, 32.0f, 0.0f}};
    return pos[i];
}

//! Direction of each rope around the Y axis (in degrees)
static const f32 ROPE_ANGLES[RPBoxField::ROPE_MAX] = {0.0f, 90.0f, 180.0f,
                                                      270.0f};
//! Place of each rope
static const nw4r::math::_VEC3 ROPE_POS[RPBoxField::ROPE_MAX] = {
    {0.0f, 0.0f, -29.0f},
    {-29.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 29.0f},
    {29.0f, 0.0f, 0.0f}};

static const char* sModelNames[RPBoxField::EModel_Gym] = {
    "box_ring",     "box_hall",      "box_light",    "box_corner_B",
    "box_corner_R", "box_corner_W1", "box_corner_W2"};
static const char* sGymModelNames[1] = {"box_gym"};
//! Names of the light and fog resources, by EType
static const char* sSceneNames[2] = {"box_ring", "box_gym"};
//! Light files: the ring, then the modes from RPBoxMain::EMode_Mitt on
static const char* sLightFiles[4] = {
    "EnvMain/scene_Light_MainGame.plight",
    "EnvMiniGame/scene_Light_MiniGame03.plight",
    "EnvMiniGame/scene_Light_MiniGame02.plight",
    "EnvMiniGame/scene_Light_MiniGame01.plight"};
static const char* sLightMapFiles[2] = {"EnvMain/scene_Lm_MainGame.plmap",
                                        "EnvMiniGame/scene_Lm_MiniGame.plmap"};
static const char* sBloomFiles[2] = {"EnvMain/box_ring.pblm",
                                     "EnvMiniGame/box_gym.pblm"};
//! Rope and its shadow
static const char* sRopeModelNames[2] = {"box_rope", "box_rope_kage"};

//! Direction of each wall
static const nw4r::math::VEC3* sWallNormals[RPBoxField::WALL_MAX] = {
    &RPUtlDohMath::AXIS_XP, &RPUtlDohMath::AXIS_ZP, &RPUtlDohMath::AXIS_XN,
    &RPUtlDohMath::AXIS_ZN, &RPUtlDohMath::AXIS_YN};

/**
 * @brief Sets one column of a matrix
 */
static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3* pVec) {
    if (pVec != NULL) {
        pMtx->m[0][col] = pVec->x;
        pMtx->m[1][col] = pVec->y;
        pMtx->m[2][col] = pVec->z;
    }
}

/**
 * @brief Tests whether a value is between two others
 */
static inline BOOL IsBetween(f32 value, f32 min, f32 max) {
    return min < value && value < max;
}

/**
 * @brief Tests whether a mode takes place in the gym
 */
static inline BOOL IsTraining(RPBoxMain::EMode mode) {
    BOOL ret = TRUE;
    BOOL isMitt = TRUE;
    if (mode != RPBoxMain::EMode_Mitt && mode != RPBoxMain::EMode_Ball) {
        isMitt = FALSE;
    }
    if (!isMitt && mode != RPBoxMain::EMode_Sandbag) {
        ret = FALSE;
    }
    return ret;
}

/**
 * @brief Puts the joints of a model at the nodes of the rope
 * @details The shadow has the same joints, turned flat. They stay at the height
 * of the rope at rest, and its mesh hangs below them on the floor. The two end
 * joints of the shadow keep their rotation.
 *
 * @param pModel One of the two models of the rope
 */
void RPBoxField::Rope::EditWorldMtx(RPGrpModel* pModel) {
    if (pModel == mpModels[0]) {
        nw4r::math::VEC3 normal(-1.0f * mNormal.x, -1.0f * mNormal.y,
                                -1.0f * mNormal.z);

        for (u16 i = 0; i < NODE_MAX; i++) {
            nw4r::math::MTX34* pMtx = pModel->ReferWorldMtx(i);

            if (i < NODE_MAX - 1) {
                nw4r::math::VEC3 axis;
                nw4r::math::VEC3Sub(&axis, &mNodes[i + 1].pos, &mNodes[i].pos);
                nw4r::math::VEC3Normalize(&axis, &axis);

                SetColumn(pMtx, 0, &axis);
                SetColumn(pMtx, 2, &normal);
                RPUtlDohMath::MTX34Normalize(pMtx, pMtx,
                                             RPUtlDohMath::AxisOrder_XZ);
            }

            pMtx->_03 = mNodes[i].pos.x;
            pMtx->_13 = mNodes[i].pos.y;
            pMtx->_23 = mNodes[i].pos.z;
        }
    } else if (pModel == mpModels[1]) {
        for (u16 i = 0; i < NODE_MAX; i++) {
            nw4r::math::MTX34* pMtx = pModel->ReferWorldMtx(i);
            const nw4r::math::MTX34* pRopeMtx = mpModels[0]->GetWorldMtxPtr(i);

            if (i != 0 && i < NODE_MAX - 1) {
                nw4r::math::MTX34Copy(pMtx, pRopeMtx);
                SetColumn(pMtx, 1, &RPUtlDohMath::AXIS_YP);
                RPUtlDohMath::MTX34Normalize(pMtx, pMtx,
                                             RPUtlDohMath::AxisOrder_YX);
            } else {
                pMtx->_03 = pRopeMtx->_03;
                pMtx->_23 = pRopeMtx->_23;
            }

            pMtx->_13 = ROPE_HEIGHT;
        }
    }
}

// MATCH: Not in the game, only the order of the constants shows that something
// used ApplyCollision here. The name is a guess.
void RPBoxField::Rope::Update() {
    ApplyCollision();
}

/**
 * @brief Keeps a sphere inside of the rope
 * @details Only the direction along the rope and the one away from the ring
 * count, not the height. Behind the rope, one half of the depth pushes the
 * sphere back, the other half pushes the two nodes beside it outwards.
 *
 * @param pCollider Sphere
 */
void RPBoxField::Rope::Collide(RPUtlCollider* pCollider) {
    nw4r::math::VEC2 pos(nw4r::math::VEC3Dot(&mAxis, &pCollider->mPos),
                         nw4r::math::VEC3Dot(&mNormal, &pCollider->mPos));
    nw4r::math::VEC2 last;
    f32 radius = pCollider->mRadius;

    for (int i = 0; i < NODE_MAX; i++) {
        nw4r::math::VEC2 node(nw4r::math::VEC3Dot(&mAxis, &mNodes[i].pos),
                              nw4r::math::VEC3Dot(&mNormal, &mNodes[i].pos));

        if (i > 0 && last.x <= pos.x && pos.x < node.x) {
            f32 slope = (last.y - node.y) / (last.x - node.x);
            f32 depth =
                slope * (pos.x - node.x) + node.y - (pos.y + radius);

            if (depth < 0.0f) {
                nw4r::math::VEC3 push;
                nw4r::math::VEC3Scale(&push, &mNormal, depth);
                pCollider->AddPush(&push, 0.5f);

                nw4r::math::VEC3Scale(&push, &push, -0.5f);
                mNodes[i].AddPush(push);
                mNodes[i - 1].AddPush(push);
            }
        }

        last = node;
    }
}

/**
 * @brief Moves the nodes by the springs between them
 * @details The springs do not act along the rope. Also clears the pushes,
 * except the one of the last node, which is not used.
 */
void RPBoxField::Rope::Calc() {
    nw4r::math::VEC3 forces[NODE_MAX];
    for (int i = 0; i < NODE_MAX; i++) {
        forces[i] = RPUtlDohMath::VEC3_ZERO;
    }
    // MATCH: The loop has already cleared this one
    forces[NODE_MAX - 1] = RPUtlDohMath::VEC3_ZERO;

    for (int i = 0; i < NODE_MAX - 1; i++) {
        mNodes[i].ClearPush();

        nw4r::math::VEC3 diff;
        nw4r::math::VEC3Sub(&diff, &mNodes[i].pos, &mNodes[i + 1].pos);
        if (mNo == 0 || mNo == 2) {
            diff.x = 0.0f;
        } else {
            diff.z = 0.0f;
        }

        nw4r::math::VEC3 force;
        force.x = diff.x * ROPE_SPRING.x;
        force.y = diff.y * ROPE_SPRING.y;
        force.z = diff.z * ROPE_SPRING.z;
        for (int j = 0; j < 2; j++) {
            nw4r::math::VEC3 add;
            nw4r::math::VEC3Scale(&add, &force, j == 0 ? -1.0f : 1.0f);
            nw4r::math::VEC3Add(&forces[i + j], &forces[i + j], &add);
        }
    }

    for (int i = 1; i < NODE_MAX - 1; i++) {
        mNodes[i].vel.x *= ROPE_DAMP.x;
        mNodes[i].vel.y *= ROPE_DAMP.y;
        mNodes[i].vel.z *= ROPE_DAMP.z;

        f32 step = RPUtlDohObjMgrBase::GetStep();
        AddScaled(&mNodes[i].vel, &forces[i], step);

        step = RPUtlDohObjMgrBase::GetStep();
        AddScaled(&mNodes[i].pos, &mNodes[i].vel, step);
    }
}

/**
 * @brief Places the models and puts the nodes at rest
 * @details The models are calculated once without the callback, which gives the
 * rest positions of the nodes.
 */
void RPBoxField::Rope::Reset() {
    nw4r::math::MTX34 mtx;
    PSMTXRotRad(mtx, 'y', NW4R_MATH_DEG_TO_RAD(ROPE_ANGLES[mNo]));
    PSMTXTransApply(mtx, mtx, ROPE_POS[mNo].x, ROPE_POS[mNo].y,
                    ROPE_POS[mNo].z);

    mAxis.x = mtx._00;
    mAxis.y = mtx._10;
    mAxis.z = mtx._20;
    mNormal.x = mtx._02;
    mNormal.y = mtx._12;
    mNormal.z = mtx._22;
    nw4r::math::VEC3Scale(&mNormal, &mNormal, -1.0f);

    for (int i = 0; i < MODEL_MAX; i++) {
        mpModels[i]->SetDrawGroup(0);
        if (mpModels[i]->GetScnObj() != NULL) {
            mpModels[i]->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
        }
        mpModels[i]->SetCallback(NULL);
        mpModels[i]->Calc();
        mpModels[i]->SetCallback(this);
    }

    for (int i = 0; i < NODE_MAX; i++) {
        const nw4r::math::MTX34* pMtx =
            mpModels[0]->GetWorldMtxPtr(static_cast<u8>(i));

        mNodes[i].pos.x = pMtx->_03;
        mNodes[i].pos.y = pMtx->_13;
        mNodes[i].pos.z = pMtx->_23;
        mNodes[i].vel = RPUtlDohMath::VEC3_ZERO;
        mNodes[i].ClearPush();
    }
}

/**
 * @brief Constructor
 *
 * @param no Side of the ring: 0 is -Z, 1 is -X, 2 is +Z, 3 is +X
 */
RPBoxField::Rope::Rope(u8 no) : mNo(no) {
    RPGrpModelResManager* pManager = RPGrpModelResManager::GetCurrent();
    void* pFile = RPBoxScene::GetStageFile2("G3D/box_ring.brres");
    RPGrpHandle handle = pManager->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile, 0);

    for (int i = 0; i < MODEL_MAX; i++) {
        mpModels[i] =
            RPGrpModel::Construct(handle, sRopeModelNames[i], 3, 0, 0);
        mpModels[i]->CreateRecord(RPBoxReplay::FRAME_MAX);
    }
}

void RPBoxField::Collider::OnHit(RPUtlCollider* /* pOther */,
                                 const RPUtlColliderHit* /* pHit */,
                                 f32 /* step */) {}

void RPBoxField::Collider::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

/**
 * @brief Creates the description of the collider that others read
 * @details Its partKind is 0 for the floor and 1 for a wall.
 */
void RPBoxField::Collider::CreateUserData() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Field;
    pInfo->no = 0;
    pInfo->partKind = mKind;
    pInfo->partNo = 0;
    pInfo->pOwner = mpField;
    mpUserData = pInfo;
}

inline void RPBoxField::SetRopeVisible(bool visible) {
    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->SetVisible(visible);
    }
}

inline void RPBoxField::SetCornerVisible(bool visible) {
    for (int i = EModel_CornerB; i <= EModel_CornerW2; i++) {
        mpModels[i]->SetVisible(visible);
    }
}

/**
 * @brief Keeps a sphere inside of the ropes, does nothing in the gym
 */
inline void RPBoxField::CollideRope(RPUtlCollider* pCollider) {
    switch (mType) {
    case EType_Ring: {
        break;
    }
    default: {
        return;
    }
    }

    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->Collide(pCollider);
    }
}

/**
 * @brief Updates the big screen of the hall
 * @details After a reset it starts with a movie. Then the live picture and the
 * next movie take turns. With the split screen, the next movie follows at once.
 */
void RPBoxField::CalcScreen() {
    mScreenMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    switch (mScreenMgr.GetState()) {
    case EScreen_Capture: {
        // The camera films the boxers
        if (mScreenMgr.GetFrame() == 0.0f) {
            mFlags |= EFlag_Capture;
            RPBoxScene::GetInstance()
                ->GetObjManager()
                ->GetCameraManager()
                ->mpHallScreen->StartScene(RPBoxCameraHallScreen::EScene_Film);
        }

        // Swap the movie for the live picture, after the first frames
        if (mScreenMgr.GetPrevState() == EScreen_Movie &&
            mScreenMgr.GetFrame() > 1.0f && mScreenMgr.GetStep() == 0) {
            mpModels[EModel_Hall]->GetModelAnm()->Cancel(
                RPGrpModelAnm::Anm_TexPat, 0);
            mpModels[EModel_Hall]->ReplaceTexture(
                "box_TV.2", RPGrpTexture(mpCapture), true);
            mpModels[EModel_Hall]->GetModelAnm()->Cancel(
                RPGrpModelAnm::Anm_TexSrt, 0);
            mpModels[EModel_Hall]->GetModelAnm()->Start(
                RPGrpModelAnm::Anm_TexSrt, 1);
            mpModels[EModel_Hall]->GetModelAnm()->SetUpdateRate(
                RPGrpModelAnm::Anm_TexSrt, 1, 0.0f);
            mScreenMgr.SetStep(1);
        } else if (mScreenMgr.GetFrame() >= CAPTURE_LENGTH) {
            mScreenMgr.ChangeState(EScreen_Movie);
        }
        break;
    }

    case EScreen_Movie: {
        f32 wait = 15.0f;

        // The camera stops and the next movie starts
        if (mScreenMgr.GetFrame() == 0.0f) {
            RPBoxScene::GetInstance()
                ->GetObjManager()
                ->GetCameraManager()
                ->mpHallScreen->StartScene(RPBoxCameraHallScreen::EScene_Stop);

            mMovieFrame = 0.0f;
            if (++mMovie > MOVIE_MAX - 1) {
                mMovie = 0;
            }

            mpModels[EModel_Hall]->GetModelAnm()->Start(
                RPGrpModelAnm::Anm_TexPat, 0, 1.0f);
            mpModels[EModel_Hall]->GetModelAnm()->SetUpdateRate(
                RPGrpModelAnm::Anm_TexPat, 0, 0.0f);
            mpModels[EModel_Hall]->GetModelAnm()->Cancel(
                RPGrpModelAnm::Anm_TexSrt, 1);
            mpModels[EModel_Hall]->GetModelAnm()->Start(
                RPGrpModelAnm::Anm_TexSrt, 0);
            mFlags &= ~EFlag_Capture;
        }

        // The movies follow each other in one animation. The picture stands
        // still before and after a movie
        if (IsBetween(mScreenMgr.GetFrame(), wait, MOVIE_LENGTH + wait)) {
            mMovieFrame += RPBoxScene::GetInstance()->GetFrameStep();
        }

        mpModels[EModel_Hall]->GetModelAnm()->SetFrame(
            RPGrpModelAnm::Anm_TexSrt, 0,
            MOVIE_LENGTH * mMovie + mMovieFrame);
        mpModels[EModel_Hall]->GetModelAnm()->SetUpdateRate(
            RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);

        if (mScreenMgr.GetFrame() >= 1.0f + (2.0f * wait + MOVIE_LENGTH)) {
            if (RPBoxScene::GetInstance()->GetCameraChanger()->GetSplit() ==
                RPBoxCameraChanger::ESplit_Half) {
                mScreenMgr.Reset(EScreen_Movie);
            } else {
                mScreenMgr.ChangeState(EScreen_Capture);
            }
        }
        break;
    }
    }
}

/**
 * @brief Shows the hall, and hides what is between the camera and the ring
 * @details The ropes and corners on the side of the camera are hidden in the
 * view of a boxer while RPBoxScene::mIsXluSnap is set, and in a replay.
 */
void RPBoxField::HideNear() {
    RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);
    RPGrpCamera* pCamera = RPGrpRenderer::GetCurrentCamera();

    mpModels[EModel_Hall]->SetVisible(true);

    // Clip tells whether the light is out of the view
    nw4r::math::MTX34 mtx;
    PSMTXTrans(mtx, 0.0f, 55.0f, 0.0f);
    BOOL isClip = RPGrpRenderer::GetCurrentView()->Clip(
            nw4r::math::VEC3(mtx._03, mtx._13, mtx._23), 35.0f);
    mpModels[EModel_Light]->SetVisible(!isClip);

    SetRopeVisible(true);
    SetCornerVisible(true);

    for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
        if ((RPBoxScene::GetInstance()
                 ->GetObjManager()
                 ->GetBoxer(i)
                 ->IsOwnView() &&
             RPBoxScene::GetInstance()->mIsXluSnap == TRUE) ||
            (i == 0 && RPBoxScene::GetInstance()->GetReplay()->IsPlay())) {

            // GetForward points from the target back to the camera
            if (mType == EType_Ring) {
                for (int j = 0; j < ROPE_MAX; j++) {
                    if (nw4r::math::VEC3Dot(&mpRopes[j]->mNormal,
                                            &pCamera->GetForward()) >= 0.5f) {
                        mpRopes[j]->SetVisible(false);
                    }
                }

                for (int j = EModel_CornerB; j <= EModel_CornerW2; j++) {
                    nw4r::math::VEC3 dir = mCornerPos[j - EModel_CornerB];
                    dir.y = 0.0f;
                    nw4r::math::VEC3Normalize(&dir, &dir);

                    if (nw4r::math::VEC3Dot(&dir, &pCamera->GetForward()) >=
                        0.5f) {
                        mpModels[j]->SetVisible(false);
                    }
                }
            }
        }
    }
}

/**
 * @brief Shows or hides the models for the view that is drawn now
 * @details EView_HallScreen is the picture of the big screen, without the hall.
 * The field captures it for the texture of the screen.
 */
void RPBoxField::UserDraw() {
    if (!IsActive()) {
        return;
    }

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case RPBoxScene::EView_HallScreen: {
        if (RPGrpRenderer::GetDrawPass() ==
                RPGrpRenderer::RENDERPASS_DRAWBEFORE &&
            mType == EType_Ring) {
            mpModels[EModel_Hall]->SetVisible(false);
            mpModels[EModel_Light]->SetVisible(false);
            SetRopeVisible(true);
            SetCornerVisible(true);
        }
        if (RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW) {
            mpCapture->Capture();
        }
        break;
    }

    case RPBoxScene::EView_Main:
    case RPBoxScene::EView_Left:
    case RPBoxScene::EView_Right: {
        if (RPGrpRenderer::GetDrawPass() ==
                RPGrpRenderer::RENDERPASS_DRAWBEFORE &&
            mType == EType_Ring) {
            HideNear();
        }
        break;
    }
    }
}

/**
 * @brief Tests whether the live picture of the big screen is needed
 */
BOOL RPBoxField::IsDrawCapture() const {
    return mFlags & EFlag_Capture ? TRUE : FALSE;
}

/**
 * @brief Called when the scene ends, does nothing
 */
void RPBoxField::Exit() {}

/**
 * @brief Takes the ropes from the replay buffers
 */
void RPBoxField::ApplyReplay(f32 index) {
    if (mType != EType_Ring) {
        return;
    }
    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->ApplyReplay(index);
    }
}

/**
 * @brief Stores the ropes in the replay buffers
 */
void RPBoxField::StoreReplay(u16 index) {
    if (mType != EType_Ring) {
        return;
    }
    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->StoreReplay(index);
    }
}

/**
 * @brief Updates the models of the place and adds them for drawing
 * @details In the gym it also holds the noise of the gym.
 */
void RPBoxField::Entry() {
    switch (mType) {
    case EType_Ring: {
        for (int i = 0; i < EModel_Gym; i++) {
            if (i <= EModel_Light) {
                mpModels[i]->UpdateFrame();
                mpModels[i]->Calc();
            }
            RPUtlDohObjMgrBase::AddModel(mpModels[i]);
        }
        for (int i = 0; i < ROPE_MAX; i++) {
            mpRopes[i]->AddModel();
        }
        break;
    }

    case EType_Gym: {
        for (int i = EModel_Gym; i < EModel_Max; i++) {
            mpModels[i]->Calc();
            RPUtlDohObjMgrBase::AddModel(mpModels[i]);
        }
        RPBoxScene::GetInstance()->GetSound()->HoldGym();
        break;
    }
    }
}

/**
 * @brief Moves the ropes by the pushes of this step
 */
void RPBoxField::ApplyCollision() {
    switch (mType) {
    case EType_Ring: {
        break;
    }
    default: {
        return;
    }
    }

    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->ApplyCollision();
    }
}

/**
 * @brief Keeps a rigid body above the floor and inside of the walls of the gym
 */
void RPBoxField::CollideRigid(RPUtlRigidCollider* pRigid) {
    pRigid->Collide(mpFloor, 1.0f);

    switch (mType) {
    case EType_Ring: {
        break;
    }
    case EType_Gym: {
        for (int i = 0; i < WALL_MAX; i++) {
            pRigid->Collide(mpWalls[i], 1.0f);
        }
        break;
    }
    }
}

/**
 * @brief Keeps a sphere above the floor and inside of the walls of the gym
 */
void RPBoxField::CollideSphere(RPUtlCollider* pCollider) {
    RPUtlCollider::Collide(pCollider, mpFloor, 1.0f);

    switch (mType) {
    case EType_Ring: {
        break;
    }
    case EType_Gym: {
        for (int i = 0; i < WALL_MAX; i++) {
            RPUtlCollider::Collide(pCollider, mpWalls[i], 1.0f);
        }
        break;
    }
    }
}

/**
 * @brief Keeps a boxer above the floor and inside of the ropes
 */
void RPBoxField::CollideBoxer(RPBoxBoxer* pBoxer) {
    RPUtlCollider::Collide(pBoxer->mpHead->mpCollider, mpFloor, 1.0f);
    pBoxer->mpBody->mpRigid->Collide(mpFloor, 1.0f);

    for (int i = 0; i < 2; i++) {
        RPUtlCollider::Collide(pBoxer->mpArms[i]->mpCollider, mpFloor, 1.0f);
    }
    for (int i = 0; i < 2; i++) {
        if (pBoxer->mpLegs[i]->mpRigid->Collide(mpFloor, 1.0f)) {
            pBoxer->mpLegs[i]->SetHitFlag(HIT_FLOOR);
        }
    }

    // One sphere at the body and one at the head for the ropes. The boxer gets
    // the larger push in each direction, not the sum
    if (mType == EType_Ring) {
        RPUtlCollider collider;
        collider.ResetHit();

        collider.SetPos(pBoxer->mpBody->mpRigidBody->mPos);
        collider.SetRadius(3.0f);
        CollideRope(&collider);

        collider.SetPos(pBoxer->mpHead->mpRigidBody->mPos);
        collider.SetRadius(2.0f);
        CollideRope(&collider);

        if (collider.mState == RPUtlCollider::EState_Hit) {
            nw4r::math::VEC3 push;
            collider.GetPush(&push);

            RPUtlRigidCollider* pRigid = pBoxer->mpBody->mpRigid;
            pRigid->AddPush(push);
            pBoxer->mpPosture->Push(pBoxer, &push);
        }
    }
}

/**
 * @brief Moves the ropes and clears the hit of the floor
 * @details Called at the start of each step, before the collisions are tested.
 */
void RPBoxField::CalcCollision() {
    switch (mType) {
    case EType_Ring: {
        break;
    }
    default: {
        goto end;
    }
    }

    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i]->Calc();
    }

end:
    mpFloor->ClearHit();
}

/**
 * @brief Moves the floor to the height of the first boxer
 */
void RPBoxField::CalcPhysics() {
    nw4r::math::VEC3 pos(
        0.0f, RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(0)->mMtx._13,
        0.0f);
    mpFloor->SetPos(pos);
}

/**
 * @brief Updates the big screen, does nothing in the gym
 */
void RPBoxField::Calc() {
    switch (mType) {
    case EType_Ring: {
        break;
    }
    default: {
        return;
    }
    }

    CalcScreen();
}

/**
 * @brief Sets the place for the mode, with its light, fog and colliders
 */
void RPBoxField::Reset() {
    RPBoxMain::EMode mode = RPBoxScene::GetInstance()->GetMain()->GetMode();
    mType = IsTraining(mode) ? EType_Gym : EType_Ring;

    RPGrpModelScene* pScene = RPGrpModelManager::GetCurrent()->GetModelScene(0);
    RPGrpLightManager* pLightManager = pScene->GetLightManager();
    RPGrpFogManager* pFogManager = pScene->GetFogManager();
    RPGrpDrawPathLightMap* pLightMap = RPGrpModelManager::GetCurrent()
                                           ->GetDrawPathManager(0)
                                           ->GetDrawPathLightMap();
    RPGrpDrawPathBloom* pBloom = RPGrpModelManager::GetCurrent()
                                     ->GetDrawPathManager(0)
                                     ->GetDrawPathBloom();

    pLightManager->LoadScnLight(mHandles[mType], sSceneNames[mType]);
    pFogManager->LoadScnFog(mHandles[mType], sSceneNames[mType]);

    if (mType == EType_Ring) {
        pLightManager->SetBinary(RPBoxScene::GetStageFile2(sLightFiles[mType]));
    } else {
        pLightManager->SetBinary(RPBoxScene::GetStageFile2(
            sLightFiles[RPBoxScene::GetInstance()->GetMain()->GetMode() - 1]));
    }
    pLightMap->SetBinary(RPBoxScene::GetStageFile2(sLightMapFiles[mType]));
    pBloom->SetBinary(RPBoxScene::GetStageFile2(sBloomFiles[mType]));

    static_cast<Collider*>(mpFloor)->SetPlane(RPUtlDohMath::AXIS_YP);

    switch (mType) {
    case EType_Ring: {
        mScreenMgr.Reset(EScreen_Movie);
        mMovie = 0;
        mMovieFrame = 0.0f;
        for (int i = 0; i < ROPE_MAX; i++) {
            mpRopes[i]->Reset();
        }
        break;
    }

    case EType_Gym: {
        for (int i = 0; i < WALL_MAX; i++) {
            nw4r::math::VEC3 pos = GetWallPos(i);
            RPUtlCollider* pWall = mpWalls[i];
            const nw4r::math::VEC3* pNormal = sWallNormals[i];
            pWall->SetPos(pos);
            static_cast<Collider*>(mpWalls[i])->SetPlane(*pNormal);
        }
        break;
    }
    }
}

/**
 * @brief Loads the models and animations of both places
 */
void RPBoxField::LoadResource() {
    RPGrpModelResManager* pResManager = RPGrpModelResManager::GetCurrent();

    RPGrpHandle handle = pResManager->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBoxScene::GetStageFile2("G3D/box_ring.brres"), 0);
    mHandles[EType_Ring] = handle;

    for (int i = 0; i < EModel_Gym; i++) {
        mpModels[i] = RPGrpModel::Construct(handle, sModelNames[i], 3, 0, 0);

        if (i != 0 && i >= EModel_CornerB) {
            int corner = i - EModel_CornerB;
            mCornerPos[corner].x = CORNER_DISTANCE * CORNER_SIGNS[corner][0];
            mCornerPos[corner].z = CORNER_DISTANCE * CORNER_SIGNS[corner][1];
            mCornerPos[corner].y = ROPE_HEIGHT;
        }

        mpModels[i]->SetDrawGroup(0);
    }

    mpModels[EModel_Hall]->SetPriorityOpa(14);
    mpModels[EModel_Hall]->SetPriorityXlu(14);
    // Big screen: animation 0 is for the movies, 1 for the live picture
    mpModels[EModel_Hall]->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_TexSrt, 2);
    mpModels[EModel_Hall]->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_TexPat, 1);
    mpModels[EModel_Hall]->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_TexSrt, 0, handle, "box_hall");
    mpModels[EModel_Hall]->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_TexSrt, 1, handle, "box_hall2");
    mpModels[EModel_Hall]->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_TexPat, 0, handle, "box_hall");

    mpModels[EModel_Light]->SetPriorityOpa(1);
    mpModels[EModel_Light]->SetPriorityXlu(1);
    mpModels[EModel_Light]->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_TexSrt, 1);
    mpModels[EModel_Light]->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_TexSrt, 0, handle, "box_light");
    mpModels[EModel_Light]->GetModelAnm()->Start(RPGrpModelAnm::Anm_TexSrt, 0);

    for (int i = 0; i < ROPE_MAX; i++) {
        mpRopes[i] = new Rope(i);
    }

    mHandles[EType_Gym] = pResManager->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBoxScene::GetStageFile("G3D/box_gym.brres"), 0);

    for (int i = EModel_Gym; i < EModel_Max; i++) {
        mpModels[i] = RPGrpModel::Construct(
            mHandles[EType_Gym], sGymModelNames[i - EModel_Gym], 3, 0, 0);
        mpModels[i]->SetPriorityOpa(14);
        mpModels[i]->SetPriorityXlu(2);
    }
}

/**
 * @brief Creates the colliders and the texture of the big screen
 */
void RPBoxField::Create() {
    mpFloor = new Collider(this, 0);
    mpFloor->CreateUserData();

    for (int i = 0; i < WALL_MAX; i++) {
        mpWalls[i] = new Collider(this, 1);
        mpWalls[i]->CreateUserData();
    }

    unk10 = 0.01f;
    unk14 = 0.001f;

    mpCapture = new RPGrpCaptureTexture(
        RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_HallScreen),
        GX_TF_RGB565);
    mpCapture->GetCapTexture()->setWrapS(GX_REPEAT);
    mpCapture->GetCapTexture()->setWrapT(GX_REPEAT);
    // The capture also clears the alpha and the Z buffer
    mpCapture->SetEfbFlags(6);

    GXColor color = {0, 0, 0, 0};
    mpCapture->GetCapTexture()->setClearColor(color);
}

RPBoxField::~RPBoxField() {}

RPBoxField::RPBoxField() : mFlags(0) {
    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = NULL;
    }
}
