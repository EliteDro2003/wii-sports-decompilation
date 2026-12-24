#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>

#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <float.h>

// NOTE: The names of the static variables are guesses.

enum {
    STEP_WAIT = 0,
    STEP_ROLL = 10,
    STEP_LANDING = 11
};

enum {
    POSITION_PITCHER = 1,
    POSITION_INFIELD_END = 6
};

// The original has an empty static initializer, so something like this was here
static nw4r::math::VEC3 sUnused[1];

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.LenSq() <= FLT_EPSILON;
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

RPBsbFielderManager::RPBsbFielderManager()
    : unk4(STEP_WAIT),
      mTeam(0),
      unkC(-1),
      unk10(0.0f),
      mpBall(NULL),
      unk18(NULL),
      unk1C(NULL),
      mpField(NULL),
      mpJudge(NULL) {
    for (int i = 0; i < cFielderNum; i++) {
        mpFielders[i] = NULL;
    }
}

RPBsbFielderManager::~RPBsbFielderManager() {}

void RPBsbFielderManager::Configure(RPBsbField* pField) {
    mpField = pField;
    unk18 = new RPBsbBall();
    unk1C = new RPBsbBall();
}

void RPBsbFielderManager::SetFielder(int /* team */, int no,
                                     RPBsbFielder* pFielder) {
    mpFielders[no] = pFielder;
}

void RPBsbFielderManager::Reset() {
    unk4 = STEP_WAIT;
    unk18->Reset();
    unk1C->Reset();
    unkC = -1;
    mLandingPos.x = mLandingPos.y = mLandingPos.z = 0.0f;
    mRollPos.x = mRollPos.y = mRollPos.z = 0.0f;
    mCameraPos.x = mCameraPos.y = mCameraPos.z = 0.0f;

    for (int i = 0; i < cFielderNum; i++) {
        mRanks[i] = 0;
        mInfieldRanks[i] = 0;
        mOutfieldRanks[i] = 0;
    }
}

void RPBsbFielderManager::ResetFielders() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->Reset();
        pFielder->SetGravity();
    }
}

void RPBsbFielderManager::ResetPosition() {
    RPUtlVec3 pos = mpField->GetBatterPos(mTeam);
    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    SetColumn(&mtx, 3, pos);

    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->mMtx = mtx;
        pFielder->ResetLastPos();
    }
}

void RPBsbFielderManager::SetHomePos() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->mHomePos = mpField->GetPitchPos(pFielder->mPosition);
    }
}

void RPBsbFielderManager::HideFielders() {
    for (int i = 0; i < cFielderNum; i++) {
        mpFielders[i]->ResetToHome();
    }
}

void RPBsbFielderManager::PlaceFielders() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->StartReturn(pFielder->GetHomePos(), true);

        if (pFielder->IsInfielder()) {
            pFielder->SetSpeed(2.0f, 1.0f);
        } else {
            pFielder->SetSpeed(3.0f, 1.0f);
        }
    }
}

void RPBsbFielderManager::StartReady() {
    for (int i = 0; i < cFielderNum; i++) {
        mpFielders[i]->VF_0x44();
    }
}

void RPBsbFielderManager::ReturnOthers(int position) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (position != pFielder->mPosition) {
            pFielder->ReturnHome();
        }
    }
}

bool RPBsbFielderManager::IsAnyVF_0x50(int* pPosition) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder->VF_0x50()) {
            if (pPosition != NULL) {
                *pPosition = pFielder->mPosition;
            }
            return true;
        }
    }

    return false;
}

bool RPBsbFielderManager::IsAnyVF_0x5C() {
    for (int i = 0; i < cFielderNum; i++) {
        if (mpFielders[i]->VF_0x5C()) {
            return true;
        }
    }

    return false;
}

bool RPBsbFielderManager::IsAnyVF_0x54(int* pPosition) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder->VF_0x54() || pFielder->VF_0x58()) {
            if (pPosition != NULL) {
                *pPosition = pFielder->mPosition;
            }
            return true;
        }
    }

    return false;
}

bool RPBsbFielderManager::IsAllVF_0x4C() {
    for (int i = 0; i < cFielderNum; i++) {
        if (!mpFielders[i]->VF_0x4C()) {
            return false;
        }
    }

    return true;
}

RPUtlVec3 RPBsbFielderManager::GetPredictedPos() const {
    return unk18->mpPhysics->GetPos();
}

bool RPBsbFielderManager::IsPredictedLanded() const {
    return unk18->mpPhysics->mIsLanded;
}

RPUtlVec3 RPBsbFielderManager::GetLandingPos() {
    RPUtlVec3 pos;
    pos = mLandingPos;
    return pos;
}

RPUtlVec3 RPBsbFielderManager::GetRollPos() {
    RPUtlVec3 pos;
    pos = mRollPos;
    return pos;
}

bool RPBsbFielderManager::IsInfield(int position) const {
    if (position >= POSITION_PITCHER && position <= POSITION_INFIELD_END) {
        return true;
    }

    return false;
}

RPBsbFielder* RPBsbFielderManager::GetFielder(int no) const {
    return mpFielders[no];
}

void RPBsbFielderManager::Calc(f32 step) {
    static f32 sPredictTime = 3.0f;

    RPBsbBall* pBall = mpBall;

    switch (unk4) {
    case STEP_WAIT:
        if (pBall->mpPhysics->mIsFlying) {
            unk1C->Copy(*pBall);
            unk4 = STEP_ROLL;
        }
        break;

    case STEP_ROLL:
        unk18->Copy(*pBall);
        PredictRoll(step);
        CalcRanks(unk18->mpPhysics->GetPos());

        SetRanks();

        CalcInfieldRanks(unk18->mpPhysics->GetPos());
        CalcOutfieldRanks(unk18->mpPhysics->GetPos());
        SetGroupRanks();
        unk10 = 0.0f;
        unk4++;
        break;

    case STEP_LANDING:
        PredictLanding(step);
        ChooseCatcher();
        unk10 += step;
        if (unk10 > sPredictTime) {
            unk4 = STEP_ROLL;
        }
        break;

    default:
        break;
    }

    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->mpBall = pBall;
        pFielder->Move(step);
    }
}

inline void RPBsbFielderManager::SetRanks() {
    for (int i = 0; i < cFielderNum; i++) {
        int position = mRanks[i];
        FindFielder(position)->mRank = i;
    }
}

void RPBsbFielderManager::CalcView() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder != NULL) {
            pFielder->mCameraPos = mCameraPos;
            pFielder->CalcFace();
        }
    }
}

void RPBsbFielderManager::SetSide(int side) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder != NULL) {
            pFielder->SetSide(side);
        }
    }
}

void RPBsbFielderManager::PredictRoll(f32 /* step */) {
    RPBsbBall* pBall = unk18;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;

    static int sFrameNum = 60;
    static f32 sStep = 1.0f;
    static RPBsbKCol::Result sHit;

    for (int i = 0; i < sFrameNum; i++) {
        pBall->Calc(sStep);
        if (mpField->CheckBall(&sHit, pBall)) {
            mRollPos = pPhysics->GetPos();
            mRollPos.y = 0.0f;
        }
    }
}

void RPBsbFielderManager::PredictLanding(f32 step) {
    RPBsbBallPhysics* pPhysics = unk1C->mpPhysics;
    RPBsbBall* pBall = unk1C;

    static int sFrameNum = 60;
    static f32 sStep = 1.0f;
    static RPBsbKCol::Result sHit;

    if (!pPhysics->mIsLanded) {
        for (int i = 0; i < sFrameNum; i++) {
            RPUtlVec3 last = pPhysics->GetPos();
            pBall->Calc(sStep * step);
            RPUtlVec3 pos = pPhysics->GetPos();

            if (mpField->CheckBall(&sHit, pBall)) {
                mLandingPos = pos;
                mLandingPos.y = 0.0f;
                break;
            }

            if (pos.y < 0.0f) {
                mLandingPos = (last + pos) * 0.5f;
                mLandingPos.y = 0.0f;
                pPhysics->mIsLanded = true;
                break;
            }
        }
    }
}

void RPBsbFielderManager::ChooseCatcher() {
    static f32 sCatchRange = 10.0f;

    RPBsbBallPhysics* pPhysics = unk1C->mpPhysics;
    RPUtlVec3 landing = mLandingPos;

    if (unkC < 0 && pPhysics->mIsLanded && !IsZero(landing)) {
        f32 dists[cFielderNum];
        for (int i = 0; i < cFielderNum; i++) {
            RPUtlVec3 diff = landing - mpFielders[i]->GetPos();
            dists[i] = nw4r::math::VEC3Len(&diff);
        }

        RPBsbFielder* pFielder;
        int owner = -1;
        f32 min = 9999.9f;
        for (int i = 0; i < cFielderNum; i++) {
            pFielder = mpFielders[i];
            if (dists[i] < min) {
                owner = pFielder->mPlayerNo;
                min = dists[i];
            }
        }

        if (min < sCatchRange) {
            unkC = owner;
        }
    }
}

void RPBsbFielderManager::CalcRanks(const RPUtlVec3& rPos) {
    RPBsbFielder* pFielder;
    f32 dists[cFielderNum];

    for (int i = 0; i < cFielderNum; i++) {
        RPUtlVec3 diff = rPos - mpFielders[i]->GetPos();
        dists[i] = nw4r::math::VEC3Len(&diff);
        mRanks[i] = 0;
    }

    for (int i = 0; i < cFielderNum; i++) {
        f32 dist = dists[i];
        int rank = 0;
        for (int j = 0; j < cFielderNum; j++) {
            if (dists[j] < dist) {
                rank++;
            }
        }

        pFielder = mpFielders[i];
        // The next ones are for fielders with the same distance
        for (int j = 0; j < cFielderNum; j++) {
            if (mRanks[rank] == 0) {
                mRanks[rank] = pFielder->mPosition;
                break;
            }
            rank++;
        }
    }
}

void RPBsbFielderManager::CalcInfieldRanks(const nw4r::math::VEC3& rPos) {
    RPBsbFielder* pFielder;
    f32 dists[cFielderNum];

    for (int i = cInfieldBegin; i <= cInfieldEnd; i++) {
        RPUtlVec3 pos = mpFielders[i]->GetPos();
        pos.y = 0.0f;
        RPUtlVec3 dir = rPos;
        dir.y = 0.0f;
        Normalize(&pos);
        Normalize(&dir);

        f32 dot = Clamp(nw4r::math::VEC3Dot(&pos, &dir), -1.0f, 1.0f);
        dists[i] = -1.0f * dot + 1.0f;
        mInfieldRanks[i] = 0;
    }

    for (int i = cInfieldBegin; i <= cInfieldEnd; i++) {
        f32 dist = dists[i];
        int rank = 0;
        for (int j = cInfieldBegin; j <= cInfieldEnd; j++) {
            if (dists[j] < dist) {
                rank++;
            }
        }

        pFielder = mpFielders[i];
        int no = cInfieldBegin + rank;
        for (int j = 0; j < cInfieldNum; j++) {
            if (mInfieldRanks[no] == 0) {
                mInfieldRanks[no] = pFielder->mPosition;
                break;
            }
            no++;
        }
    }
}

void RPBsbFielderManager::CalcOutfieldRanks(const nw4r::math::VEC3& rPos) {
    RPBsbFielder* pFielder;
    f32 dists[cFielderNum];

    for (int i = cOutfieldBegin; i <= cOutfieldEnd; i++) {
        RPUtlVec3 pos = mpFielders[i]->GetPos();
        pos.y = 0.0f;
        RPUtlVec3 dir = rPos;
        dir.y = 0.0f;
        Normalize(&pos);
        Normalize(&dir);

        f32 dot = Clamp(nw4r::math::VEC3Dot(&pos, &dir), -1.0f, 1.0f);
        dists[i] = -1.0f * dot + 1.0f;
        mOutfieldRanks[i] = 0;
    }

    for (int i = cOutfieldBegin; i <= cOutfieldEnd; i++) {
        f32 dist = dists[i];
        int rank = 0;
        for (int j = cOutfieldBegin; j <= cOutfieldEnd; j++) {
            if (dists[j] < dist) {
                rank++;
            }
        }

        pFielder = mpFielders[i];
        int no = cOutfieldBegin + rank;
        for (int j = 0; j < cOutfieldNum; j++) {
            if (mOutfieldRanks[no] == 0) {
                mOutfieldRanks[no] = pFielder->mPosition;
                break;
            }
            no++;
        }
    }
}

RPBsbFielder* RPBsbFielderManager::FindFielder(int position) const {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (position == pFielder->mPosition) {
            return pFielder;
        }
    }

    return NULL;
}

void RPBsbFielderManager::SetGroupRanks() {
    for (int i = 0, no = cInfieldBegin; i < cInfieldNum; i++, no++) {
        int position = mInfieldRanks[no];
        FindFielder(position)->mGroupRank = i;
    }

    for (int i = 0, no = cOutfieldBegin; i < cOutfieldNum; i++, no++) {
        int position = mOutfieldRanks[no];
        FindFielder(position)->mGroupRank = i;
    }
}
