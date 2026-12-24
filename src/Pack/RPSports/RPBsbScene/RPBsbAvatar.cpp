#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel/RPSysKokeshiManager.h>
#include <Pack/RPKernel/RPSysMiddleDB.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

// NOTE: The names of the static variables are guesses.

static const char* sAnmFileName = "motion/G3D/bbl_avatar_anim.brres";

//! Distance from the head joint to the eyes
static f32 sHeadCenter = 4.0f;
//! Limits of the look direction, along the up and front axes of the head
static f32 sLookUpMin = -0.2f;
static f32 sLookUpMax = 0.4f;
static f32 sLookFrontMin = 0.2f;
//! Part of the way that mLookRatio moves per frame
static f32 sLookSpeed = 0.1f;

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.x * rVec.x + rVec.y * rVec.y + rVec.z * rVec.z <= FLT_EPSILON;
}

RPBsbAvatar::RPBsbAvatar(int /* unk */)
    : mIsOfficial(FALSE),
      mIsCpu(TRUE),
      mCpuID(0),
      mCpuIndex(0),
      mpKokeshi(NULL),
      mpFaceChanger(NULL),
      mpModelAnm(NULL),
      unk4C(NULL),
      mpCtrl(NULL),
      mpBall(NULL),
      mpField(NULL),
      mpSound3D(NULL),
      mpSound(NULL),
      mpGround(NULL),
      unk68(NULL),
      mSide(-1),
      mIsVisible(true),
      mIsLeftHanded(false),
      mIsCpuTeam(false),
      mViewNum(2),
      mLeftWristJoint(0),
      mRightWristJoint(0),
      mBodyJoint(0),
      mTeam(0),
      mRemoteFlag(0),
      mPlayerNo(0),
      mTeamColor(0),
      mPosition(0),
      mTimeStep(1.0f),
      mStateStep(0),
      mStateTimer(0.0f),
      mIsLooking(false),
      mLookRatio(0.0f),
      unk12C(0.0f),
      unk130(0.0f),
      unk134(0.0f),
      unk138(0.0f),
      unk13C(0.0f),
      unk140(0.0f),
      unk144(1.0f),
      mIsFaceDirty(false) {}

RPBsbAvatar::~RPBsbAvatar() {}

/**
 * @brief Creates the animation, the sounds and the ground result
 * @details A derived class creates the Mii after this.
 */
void RPBsbAvatar::LoadResource() {
    mpModelAnm = new RPBsbModelAnm();
    mpSound3D = new RPBsbSound3DActor();
    mpSound = new RPBsbSoundActor();
    mpGround = new RPBsbKCol::Result();
}

void RPBsbAvatar::Create() {}

/**
 * @brief Loads the file with the animations of all players
 *
 * @return Resource handle for RegistAnm
 */
RPGrpHandle RPBsbAvatar::LoadAnm() {
    void* pFile = RPUtlResourceManager::instance()->GetFile(
        sAnmFileName, RPUtlResourceManager::EArchive_GameCommon);

    return RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);
}

/**
 * @brief Adds an animation of the body
 *
 * @param idx Index in the animation buffer
 * @param pName Name in the file
 * @param handle Resource handle from LoadAnm
 */
void RPBsbAvatar::RegistAnm(u32 idx, const char* pName, RPGrpHandle handle) {
    mpKokeshi->GetBodyModel()->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_Chr, idx, handle, pName);
}

/**
 * @brief Resets the pose, the state values and the look direction
 */
void RPBsbAvatar::Reset() {
    mOffset.x = mOffset.y = mOffset.z = 0.0f;
    mCameraPos.x = mCameraPos.y = mCameraPos.z = 0.0f;
    RPUtlMath::Identity(&mMtx);
    RPUtlMath::Identity(&unkAC);

    mTimeStep = 1.0f;
    mStateStep = 0;
    mStateTimer = 0.0f;
    mIsLooking = false;
    mLookRatio = 0.0f;
    unk144 = 1.0f;
    mLookPos.x = mLookPos.y = mLookPos.z = 0.0f;

    mpKokeshi->SetReverseCulling(mIsLeftHanded);

    mpKokeshi->GetBodyModel()->SetPriorityOpa(12);
    mpKokeshi->GetBodyModel()->SetPriorityXlu(12);
    mpKokeshi->GetHeadModel()->SetPriorityOpa(12);
    mpKokeshi->GetHeadModel()->SetPriorityXlu(12);
    mpKokeshi->GetLeftHand()->SetPriorityOpa(12);
    mpKokeshi->GetLeftHand()->SetPriorityXlu(12);
    mpKokeshi->GetRightHand()->SetPriorityOpa(12);
    mpKokeshi->GetRightHand()->SetPriorityXlu(12);
}

void RPBsbAvatar::Move(f32 /* step */) {
    mIsFaceDirty = true;
}

/**
 * @brief Tests whether the Mii comes from the console's Mii Channel
 */
BOOL RPBsbAvatar::IsOfficial() {
    RPSysKokeshiGenInfo info = mpKokeshi->GetGenInfo();

    if (info.GetLocation().GetDataSource() == RFLDataSource_Official) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Gets the name to show
 * @details The name of a CPU character comes from the CPU data, any other name
 * comes from the Mii.
 */
const wchar_t* RPBsbAvatar::GetName() {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    RPSysKokeshiGenInfo info = mpKokeshi->GetGenInfo();

    if (info.GetLocation().GetDataSource() == RFLDataSource_Middle) {
        return pCpuData->FindBsb(mCpuID)->GetName();
    }

    return mpKokeshi->GetName();
}

/**
 * @brief Chooses the Mii
 * @details A player gets the own Mii. A CPU player gets a Mii of the Mii
 * Channel when mIsOfficial is set and there is one, or else the Mii of the CPU
 * character mCpuID.
 *
 * @param pInfo[out] Settings for the Mii
 */
void RPBsbAvatar::SetupGenInfo(RPSysKokeshiGenInfo* pInfo) {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    RPSysMiddleDB* pMiddleDB = pCpuData->GetMiddleDB();
    u8 team = mTeam;

    pInfo->SetViewNum(mViewNum);

    if (!mIsCpu) {
        pInfo->SetGenType(RPSysKokeshiManager::cGenType_Player);
        pInfo->SetPlayerNo(team);
        return;
    }

    RPSysKokeshiLocation location;

    if (mIsOfficial == TRUE && RPSysKokeshiManager::GetOfficialDBValidNum()) {
        location.SetDataSource(RFLDataSource_Official);
        pInfo->SetGenType(RPSysKokeshiManager::cGenType_Friend);
        pInfo->SetLocation(location);
        return;
    }

    mCpuIndex = pCpuData->FindBsb(mCpuID)->GetIndex();
    pMiddleDB->SetCurrentIndex(mCpuIndex);
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(pMiddleDB);
    pInfo->SetGenType(RPSysKokeshiManager::cGenType_Friend);
    pInfo->SetLocation(location);
}

/**
 * @brief Sets mIsLeftHanded to the batting hand of the CPU character
 */
void RPBsbAvatar::InitCpuBatHand() {
    if (RPSportsBaseScene::GetInstance()
            ->GetCpuData()
            ->FindBsb(mCpuID)
            ->GetBsbBatHand() == 0) {
        mIsLeftHanded = false;
    } else {
        mIsLeftHanded = true;
    }
}

/**
 * @brief Sets mIsLeftHanded to the pitching hand of the CPU character
 */
void RPBsbAvatar::InitCpuHand() {
    if (RPSportsBaseScene::GetInstance()
            ->GetCpuData()
            ->FindBsb(mCpuID)
            ->GetBsbPitchHand() == 0) {
        mIsLeftHanded = false;
    } else {
        mIsLeftHanded = true;
    }
}

/**
 * @brief Sets the team and the remote that plays the sounds
 *
 * @param team Team index, 0 or 1
 * @param channel Remote channel, or a negative value for a CPU team
 */
void RPBsbAvatar::SetTeam(int team, int channel) {
    mTeam = team;

    if (channel < 0) {
        mRemoteFlag = 0;
    } else {
        mRemoteFlag = 1 << channel;
    }
}

/**
 * @brief Sets the matrix and the scale of the body model
 */
void RPBsbAvatar::SetModelMtx(const nw4r::math::VEC3& rScale,
                              const nw4r::math::MTX34& rMtx) {
    RPGrpModel* pBody = mpKokeshi->GetBodyModel();

    if (pBody->GetScnObj() != NULL) {
        pBody->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }

    pBody->SetBaseScale(rScale);
}

void RPBsbAvatar::SetGround(const RPBsbKCol::Result& rResult) {
    *mpGround = rResult;
}

/**
 * @brief Advances the animation and poses the body
 *
 * @param step Time in frames
 */
void RPBsbAvatar::CalcAnm(f32 step) {
    RPGrpModel* pBody = mpKokeshi->GetBodyModel();

    mpModelAnm->Calc(step);
    pBody->UpdateFrame();
    pBody->Calc();
}

/**
 * @brief Builds a head matrix that faces the look position
 * @details The columns of a head matrix are the up, front and side axes. The
 * look direction is limited: only a little up or down, and always to the front.
 *
 * @param rBase Head matrix without the turn, the limits belong to its axes
 * @param pOut[out] Head matrix
 */
void RPBsbAvatar::CalcLookMtx(const nw4r::math::MTX34& rBase,
                              nw4r::math::MTX34* pOut) {
    RPUtlVec3 baseUp = RPUtlMath::GetColumn(rBase, 0);
    RPUtlVec3 baseFront = RPUtlMath::GetColumn(rBase, 1);
    RPUtlVec3 trans = RPUtlMath::GetColumn(rBase, 3);

    RPUtlVec3 eye(sHeadCenter, 0.0f, 0.0f);
    eye = RPUtlMath::MultVec(rBase, eye);

    RPUtlVec3 front = mLookPos - eye;
    if (IsZero(front)) {
        front = baseFront;
    } else {
        nw4r::math::VEC3Normalize(&front, &front);
    }

    // Keep the direction in front of the head
    RPUtlVec3 axis;
    RPUtlVec3 proj;
    axis = baseFront;
    f32 dot = RPUtlMath::Project(front, axis, &proj);
    if (dot < sLookFrontMin) {
        axis *= sLookFrontMin;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    }

    // Limit the angle up and down
    axis = baseUp;
    dot = RPUtlMath::Project(front, axis, &proj);
    if (dot > sLookUpMax) {
        axis *= sLookUpMax;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    } else if (dot < sLookUpMin) {
        axis *= sLookUpMin;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    }

    // Build the axes around the direction
    RPUtlVec3 up;
    RPUtlVec3 side;
    up = baseUp;
    nw4r::math::VEC3Cross(&side, &up, &front);
    nw4r::math::VEC3Normalize(&side, &side);
    nw4r::math::VEC3Cross(&up, &front, &side);

    SetColumn(pOut, 0, up);
    SetColumn(pOut, 1, front);
    SetColumn(pOut, 2, side);
    SetColumn(pOut, 3, trans);
}

/**
 * @brief Blends the turn of the head in or out
 *
 * @param step Time in frames
 */
void RPBsbAvatar::CalcLookRatio(f32 step) {
    if (mIsLooking) {
        mLookRatio += step * ((1.0f - mLookRatio) * sLookSpeed);
        if (mLookRatio > 0.999f) {
            mLookRatio = 1.0f;
        }
    } else {
        mLookRatio += step * (-mLookRatio * sLookSpeed);
        if (mLookRatio < 0.001f) {
            mLookRatio = 0.0f;
        }
    }
}

/**
 * @brief Gets the head matrix, turned to the look position by mLookRatio
 */
void RPBsbAvatar::GetHeadMtx(EGG::Matrix34f* pOut) {
    EGG::Matrix34f head;
    mpKokeshi->GetHeadJointMtx(&head);
    MirrorMtx(&head, 2);

    nw4r::math::MTX34 look;
    CalcLookMtx(head, &look);

    EGG::Matrix34f mtx;
    RPUtlMath::SlerpMtx(&mtx, head, look, mLookRatio);
    *pOut = mtx;
}

/**
 * @brief Gets the head matrix, turned to the look position by mLookRatio
 *
 * @param rBase Head matrix that limits the look direction
 * @param pOut[out] Head matrix
 */
void RPBsbAvatar::GetHeadMtx(const nw4r::math::MTX34& rBase,
                             EGG::Matrix34f* pOut) {
    EGG::Matrix34f head;
    mpKokeshi->GetHeadJointMtx(&head);
    MirrorMtx(&head, 2);

    nw4r::math::MTX34 look;
    CalcLookMtx(rBase, &look);

    EGG::Matrix34f mtx;
    RPUtlMath::SlerpMtx(&mtx, head, look, mLookRatio);
    *pOut = mtx;
}

/**
 * @brief Updates the expression of the Mii, at most once for each Move
 */
void RPBsbAvatar::CalcFace() {
    if (mpFaceChanger != NULL && mIsFaceDirty) {
        mpFaceChanger->Calc();
        mIsFaceDirty = false;
    }
}

/**
 * @brief Hides the head and the body when they are outside of the view
 */
void RPBsbAvatar::CalcView() {
    static f32 sRadius = 20.0f;

    RPUtlVec3 pos(mMtx._03, mMtx._13, mMtx._23);

    if (RPGrpRenderer::GetCurrentView()->Clip(pos, sRadius)) {
        mpKokeshi->GetHeadModel()->SetVisible(false);
        mpKokeshi->GetBodyModel()->SetVisible(false);
    } else {
        mpKokeshi->GetHeadModel()->SetVisible(true);
        mpKokeshi->GetBodyModel()->SetVisible(true);
    }
}

void RPBsbAvatar::SetSide(int side) {
    mSide = side;
}

void RPBsbAvatar::SetCtrl(RPBsbCtrl* pCtrl) {
    mpCtrl = pCtrl;
}

/**
 * @brief Gets the position without mOffset
 */
RPUtlVec3 RPBsbAvatar::GetPos() {
    RPUtlVec3 pos;
    f32 x, y, z;
    pos.x = x = mMtx._03;
    pos.y = y = mMtx._13;
    pos.z = z = mMtx._23;

    pos -= mOffset;
    return pos;
}

void RPBsbAvatar::SetPos(const RPUtlVec3& rPos) {
    RPUtlVec3 pos = rPos + mOffset;
    SetColumn(&mMtx, 3, pos);
}

/**
 * @brief Turns one axis of a joint around for a left-handed player
 *
 * @param pMtx[in,out] Matrix of the joint
 * @param col Column of the axis
 */
void RPBsbAvatar::MirrorMtx(nw4r::math::MTX34* pMtx, int col) {
    if (mIsLeftHanded) {
        RPUtlVec3 axis = RPUtlMath::GetColumn(*pMtx, col);
        axis *= -1.0f;
        SetColumn(pMtx, col, axis);
    }
}

void RPBsbAvatar::Draw() {}

/**
 * @brief Creates the face changer, with a random speed
 * @details The Miis then do not blink at the same time.
 */
void RPBsbAvatar::CreateFaceChanger() {
    mpFaceChanger = new RPSportsFaceChanger();
    mpFaceChanger->SetModel(mpKokeshi->GetHeadModel());
    mpFaceChanger->SetSpeed(1.0f + RPUtlMath::RandF(1.0f));
}

/**
 * @brief Closes the eyes until SetFaceNormal
 */
void RPBsbAvatar::SetFaceBlink() {
    mpFaceChanger->SetExpression(RFLExp_Blink);
}

/**
 * @brief Lets the eyes blink from time to time
 */
void RPBsbAvatar::SetFaceNormal() {
    mpFaceChanger->SetExpression(RFLExp_Normal);
}

/**
 * @brief Chooses the clothes of the team
 */
void RPBsbAvatar::SetupOverloadInfo(RPSysKokeshiOverloadInfo* pInfo) {
    if (mTeam == 0) {
        pInfo->SetClothesType(6);
    } else {
        pInfo->SetClothesType(7);
    }
}

/**
 * @brief Chooses the point that the player looks at
 */
void RPBsbAvatar::CalcLookPos() {}

/**
 * @brief Poses the head and what the player wears or holds
 */
void RPBsbAvatar::CalcParts() {}

void RPBsbAvatar::EntryBody() {
    RPGrpModel* pHead = mpKokeshi->GetHeadModel();
    mpKokeshi->GetBodyModel()->Entry();
    pHead->Entry();
}

void RPBsbAvatar::EntryLeftHand() {
    mpKokeshi->GetLeftHand()->Entry();
}

void RPBsbAvatar::EntryRightHand() {
    mpKokeshi->GetRightHand()->Entry();
}
