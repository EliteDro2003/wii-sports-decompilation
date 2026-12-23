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
//! Limits of the look direction, along the axes of the head
static f32 sLookSideMin = -0.2f;
static f32 sLookSideMax = 0.4f;
static f32 sLookFrontMin = 0.2f;
static f32 sLookSpeed = 0.1f;
static f32 sClipRadius = 20.0f;

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.x * rVec.x + rVec.y * rVec.y + rVec.z * rVec.z <= FLT_EPSILON;
}

RPBsbAvatar::RPBsbAvatar()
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
      unk58(NULL),
      mpSound3D(NULL),
      mpSound(NULL),
      mpGround(NULL),
      unk68(NULL),
      mSide(-1),
      unkF4(true),
      mIsLeftHanded(false),
      unkF6(false),
      mViewNum(2),
      unkF8(0),
      unkFC(0),
      unk100(0),
      mTeam(0),
      mViewFlag(0),
      unk10C(0),
      unk110(0),
      unk114(0),
      unk118(1.0f),
      unk11C(0),
      unk120(0.0f),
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

void RPBsbAvatar::LoadResource() {
    mpModelAnm = new RPBsbModelAnm();
    mpSound3D = new RPBsbSound3DActor();
    mpSound = new RPBsbSoundActor();
    mpGround = new RPBsbKCol::Result();
}

void RPBsbAvatar::Create() {}

RPGrpHandle RPBsbAvatar::LoadAnm() {
    void* pFile = RPUtlResourceManager::instance()->GetFile(
        sAnmFileName, RPUtlResourceManager::EArchive_GameCommon);

    return RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);
}

void RPBsbAvatar::RegistAnm(u32 idx, const char* pName, RPGrpHandle handle) {
    mpKokeshi->GetBodyModel()->GetModelAnm()->RegistFromResFile(
        RPGrpModelAnm::Anm_Chr, idx, handle, pName);
}

void RPBsbAvatar::Reset() {
    mOffset.x = mOffset.y = mOffset.z = 0.0f;
    unkE8.x = unkE8.y = unkE8.z = 0.0f;
    RPUtlMath::Identity(&mMtx);
    RPUtlMath::Identity(&unkAC);

    unk118 = 1.0f;
    unk11C = 0;
    unk120 = 0.0f;
    mIsLooking = false;
    mLookRatio = 0.0f;
    unk144 = 1.0f;
    mLookPos.x = mLookPos.y = mLookPos.z = 0.0f;

    mpKokeshi->SetReverseCulling(mIsLeftHanded);

    mpKokeshi->GetBodyModel()->SetUnk3(12);
    mpKokeshi->GetBodyModel()->SetUnk4(12);
    mpKokeshi->GetHeadModel()->SetUnk3(12);
    mpKokeshi->GetHeadModel()->SetUnk4(12);
    mpKokeshi->GetLeftHand()->SetUnk3(12);
    mpKokeshi->GetLeftHand()->SetUnk4(12);
    mpKokeshi->GetRightHand()->SetUnk3(12);
    mpKokeshi->GetRightHand()->SetUnk4(12);
}

void RPBsbAvatar::Move(f32 /* step */) {
    mIsFaceDirty = true;
}

BOOL RPBsbAvatar::IsOfficial() {
    RPSysKokeshiGenInfo info = mpKokeshi->GetGenInfo();

    if (info.GetLocation().GetDataSource() == RFLDataSource_Official) {
        return TRUE;
    }

    return FALSE;
}

const wchar_t* RPBsbAvatar::GetName() {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    RPSysKokeshiGenInfo info = mpKokeshi->GetGenInfo();

    if (info.GetLocation().GetDataSource() == RFLDataSource_Middle) {
        return pCpuData->FindBsb(mCpuID)->GetName();
    }

    return mpKokeshi->GetName();
}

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

void RPBsbAvatar::SetTeam(int team, int channel) {
    mTeam = team;

    if (channel < 0) {
        mViewFlag = 0;
    } else {
        mViewFlag = 1 << channel;
    }
}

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

void RPBsbAvatar::CalcAnm(f32 step) {
    RPGrpModel* pBody = mpKokeshi->GetBodyModel();

    mpModelAnm->Calc(step);
    pBody->UpdateFrame();
    pBody->Calc();
}

void RPBsbAvatar::CalcLookMtx(const nw4r::math::MTX34& rBase,
                              nw4r::math::MTX34* pOut) {
    RPUtlVec3 baseSide = RPUtlMath::GetColumn(rBase, 0);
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

    RPUtlVec3 axis;
    RPUtlVec3 proj;
    axis = baseFront;
    f32 dot = RPUtlMath::Project(front, axis, &proj);
    if (dot < sLookFrontMin) {
        axis *= sLookFrontMin;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    }

    axis = baseSide;
    dot = RPUtlMath::Project(front, axis, &proj);
    if (dot > sLookSideMax) {
        axis *= sLookSideMax;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    } else if (dot < sLookSideMin) {
        axis *= sLookSideMin;
        front += axis - proj;
        nw4r::math::VEC3Normalize(&front, &front);
    }

    RPUtlVec3 side;
    RPUtlVec3 up;
    side = baseSide;
    nw4r::math::VEC3Cross(&up, &side, &front);
    nw4r::math::VEC3Normalize(&up, &up);
    nw4r::math::VEC3Cross(&side, &front, &up);

    SetColumn(pOut, 0, side);
    SetColumn(pOut, 1, front);
    SetColumn(pOut, 2, up);
    SetColumn(pOut, 3, trans);
}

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

void RPBsbAvatar::CalcFace() {
    if (mpFaceChanger != NULL && mIsFaceDirty) {
        mpFaceChanger->Calc();
        mIsFaceDirty = false;
    }
}

// TODO: One load is late: the original reads sClipRadius before it saves LR.
// It matches when sClipRadius is const, but then the constant is in .sdata2.
// Tried: locals, inline helpers with values and references, both orders of the
// arguments, a named view, a struct, an array and a static member.
void RPBsbAvatar::CalcView() {
    f32 radius = sClipRadius;
    RPUtlVec3 pos(mMtx._03, mMtx._13, mMtx._23);

    if (RPGrpRenderer::GetCurrentView()->Clip(pos, radius)) {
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

void RPBsbAvatar::MirrorMtx(nw4r::math::MTX34* pMtx, int col) {
    if (mIsLeftHanded) {
        RPUtlVec3 axis = RPUtlMath::GetColumn(*pMtx, col);
        axis *= -1.0f;
        SetColumn(pMtx, col, axis);
    }
}

void RPBsbAvatar::Draw() {}

void RPBsbAvatar::CreateFaceChanger() {
    mpFaceChanger = new RPSportsFaceChanger();
    mpFaceChanger->SetModel(mpKokeshi->GetHeadModel());
    mpFaceChanger->SetSpeed(1.0f + RPUtlMath::RandF(1.0f));
}

void RPBsbAvatar::SetFaceBlink() {
    mpFaceChanger->SetExpression(RFLExp_Blink);
}

void RPBsbAvatar::SetFaceNormal() {
    mpFaceChanger->SetExpression(RFLExp_Normal);
}

void RPBsbAvatar::SetupOverloadInfo(RPSysKokeshiOverloadInfo* pInfo) {
    if (mTeam == 0) {
        pInfo->SetClothesType(6);
    } else {
        pInfo->SetClothesType(7);
    }
}

void RPBsbAvatar::VF_0x3C() {}

void RPBsbAvatar::VF_0x40() {}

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
