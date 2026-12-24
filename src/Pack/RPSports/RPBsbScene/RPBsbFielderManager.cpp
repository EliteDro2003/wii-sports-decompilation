#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>

#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <float.h>

// NOTE: The names of the static variables are guesses.

/**
 * @brief Steps of the prediction (mStep)
 */
enum {
    STEP_WAIT = 0,    //!< Before the hit
    STEP_ROLL = 10,   //!< Moves mpPredictBall and ranks the fielders
    STEP_LANDING = 11 //!< Moves mpLandingBall for a few frames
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
    : mStep(STEP_WAIT),
      mTeam(0),
      mLandingFielderNo(-1),
      mTimer(0.0f),
      mpBall(NULL),
      mpPredictBall(NULL),
      mpLandingBall(NULL),
      mpField(NULL),
      mpJudge(NULL) {
    for (int i = 0; i < cFielderNum; i++) {
        mpFielders[i] = NULL;
    }
}

RPBsbFielderManager::~RPBsbFielderManager() {}

/**
 * @brief Sets the stadium and creates the balls for the prediction
 */
void RPBsbFielderManager::Configure(RPBsbField* pField) {
    mpField = pField;
    mpPredictBall = new RPBsbBall();
    mpLandingBall = new RPBsbBall();
}

void RPBsbFielderManager::SetFielder(int /* team */, int no,
                                     RPBsbFielder* pFielder) {
    mpFielders[no] = pFielder;
}

/**
 * @brief Clears the prediction, not the fielders
 */
void RPBsbFielderManager::Reset() {
    mStep = STEP_WAIT;
    mpPredictBall->Reset();
    mpLandingBall->Reset();
    mLandingFielderNo = -1;
    mLandingPos.x = mLandingPos.y = mLandingPos.z = 0.0f;
    mRollPos.x = mRollPos.y = mRollPos.z = 0.0f;
    mCameraPos.x = mCameraPos.y = mCameraPos.z = 0.0f;

    for (int i = 0; i < cFielderNum; i++) {
        mRanks[i] = 0;
        mInfieldRanks[i] = 0;
        mOutfieldRanks[i] = 0;
    }
}

/**
 * @brief Resets all fielders and turns their gravity on
 */
void RPBsbFielderManager::ResetFielders() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->Reset();
        pFielder->SetGravity();
    }
}

/**
 * @brief Puts all fielders on the bench of their team
 */
void RPBsbFielderManager::ResetPosition() {
    RPUtlVec3 pos = mpField->GetBenchPos(mTeam);
    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    SetColumn(&mtx, 3, pos);

    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->mMtx = mtx;
        pFielder->ResetLastPos();
    }
}

/**
 * @brief Gives each fielder the place of his position
 */
void RPBsbFielderManager::SetHomePos() {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        pFielder->mHomePos = mpField->GetFielderPos(pFielder->mPosition);
    }
}

/**
 * @brief Puts all fielders on their places at once
 */
void RPBsbFielderManager::ResetToHome() {
    for (int i = 0; i < cFielderNum; i++) {
        mpFielders[i]->ResetToHome();
    }
}

/**
 * @brief Lets all fielders run to their places
 */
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
        mpFielders[i]->StartReady();
    }
}

/**
 * @brief Ends the play for all fielders but one
 *
 * @param position Position number of the fielder that goes on, or -1 for none
 */
void RPBsbFielderManager::ReturnOthers(int position) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (position != pFielder->mPosition) {
            pFielder->ReturnHome();
        }
    }
}

/**
 * @brief Tests whether a fielder has caught the ball
 *
 * @param pPosition[out] Position number of this fielder, can be NULL
 */
bool RPBsbFielderManager::HasAnyCaught(int* pPosition) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder->HasCaught()) {
            if (pPosition != NULL) {
                *pPosition = pFielder->mPosition;
            }
            return true;
        }
    }

    return false;
}

bool RPBsbFielderManager::IsAnyDropping() {
    for (int i = 0; i < cFielderNum; i++) {
        if (mpFielders[i]->IsDropping()) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tests whether a fielder jumps or dives for the ball
 *
 * @param pPosition[out] Position number of the first one, can be NULL
 */
bool RPBsbFielderManager::IsAnyJumpingOrDiving(int* pPosition) {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (pFielder->IsJumping() || pFielder->IsDiving()) {
            if (pPosition != NULL) {
                *pPosition = pFielder->mPosition;
            }
            return true;
        }
    }

    return false;
}

bool RPBsbFielderManager::IsAllWaiting() {
    for (int i = 0; i < cFielderNum; i++) {
        if (!mpFielders[i]->IsWaiting()) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Gets where the ball will be in about 60 frames
 */
RPUtlVec3 RPBsbFielderManager::GetPredictedPos() const {
    return mpPredictBall->mpPhysics->GetPos();
}

bool RPBsbFielderManager::IsPredictedLanded() const {
    return mpPredictBall->mpPhysics->mIsLanded;
}

/**
 * @brief Gets where the ball touches the stadium for the first time
 */
RPUtlVec3 RPBsbFielderManager::GetLandingPos() {
    RPUtlVec3 pos;
    pos = mLandingPos;
    return pos;
}

/**
 * @brief Gets the last place where mpPredictBall touched the stadium
 */
RPUtlVec3 RPBsbFielderManager::GetRollPos() {
    RPUtlVec3 pos;
    pos = mRollPos;
    return pos;
}

/**
 * @brief The same as RPBsbFielder::IsInfielder for a position number
 */
bool RPBsbFielderManager::IsInfield(int position) const {
    if (position >= RPBsbFielder::EPosition_Pitcher &&
        position <= RPBsbFielder::EPosition_Short) {
        return true;
    }

    return false;
}

/**
 * @brief Gets a fielder by his number in the array, which is his position - 1
 */
RPBsbFielder* RPBsbFielderManager::GetFielder(int no) const {
    return mpFielders[no];
}

/**
 * @brief Predicts the flight of the ball and moves the fielders
 *
 * @param step Time in frames
 */
void RPBsbFielderManager::Calc(f32 step) {
    //! STEP_LANDING ends after this time (frames)
    static f32 sPredictTime = 3.0f;

    RPBsbBall* pBall = mpBall;

    switch (mStep) {
    case STEP_WAIT:
        if (pBall->mpPhysics->mIsFlying) {
            mpLandingBall->Copy(*pBall);
            mStep = STEP_ROLL;
        }
        break;

    case STEP_ROLL:
        mpPredictBall->Copy(*pBall);
        PredictBall(step);

        CalcRanks(mpPredictBall->mpPhysics->GetPos());
        SetRanks();

        CalcInfieldRanks(mpPredictBall->mpPhysics->GetPos());
        CalcOutfieldRanks(mpPredictBall->mpPhysics->GetPos());
        SetGroupRanks();
        mTimer = 0.0f;
        mStep++;
        break;

    case STEP_LANDING:
        PredictLanding(step);
        ChooseLandingFielder();
        mTimer += step;
        if (mTimer > sPredictTime) {
            mStep = STEP_ROLL;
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

/**
 * @brief Gives each fielder his rank among all
 */
inline void RPBsbFielderManager::SetRanks() {
    for (int i = 0; i < cFielderNum; i++) {
        int position = mRanks[i];
        FindFielder(position)->mRank = i;
    }
}

/**
 * @brief Draws the fielders
 */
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

/**
 * @brief Moves mpPredictBall 60 frames ahead, with its bounces
 */
void RPBsbFielderManager::PredictBall(f32 /* step */) {
    RPBsbBall* pBall = mpPredictBall;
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

/**
 * @brief Moves mpLandingBall until it touches the stadium
 * @details One call moves it by 60 steps or less, so a long flight needs more
 * than one.
 *
 * @param step Time in frames
 */
void RPBsbFielderManager::PredictLanding(f32 step) {
    RPBsbBallPhysics* pPhysics = mpLandingBall->mpPhysics;
    RPBsbBall* pBall = mpLandingBall;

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

/**
 * @brief Chooses the nearest fielder when he is where the ball lands
 * @details The choice stays until Reset.
 */
void RPBsbFielderManager::ChooseLandingFielder() {
    static f32 sCatchRange = 10.0f;

    RPBsbBallPhysics* pPhysics = mpLandingBall->mpPhysics;
    RPUtlVec3 landing = mLandingPos;

    if (mLandingFielderNo < 0 && pPhysics->mIsLanded && !IsZero(landing)) {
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
            mLandingFielderNo = owner;
        }
    }
}

/**
 * @brief Ranks all fielders by the distance to a position
 *
 * @param rPos Position
 */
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
        // With the same distance, the later fielder gets the next free rank
        for (int j = 0; j < cFielderNum; j++) {
            if (mRanks[rank] == 0) {
                mRanks[rank] = pFielder->mPosition;
                break;
            }
            rank++;
        }
    }
}

/**
 * @brief Ranks the infielders by direction
 * @details The first one is the closest to the line from the home base to the
 * position.
 *
 * @param rPos Position
 */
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

        // From 0 for the same direction to 2 for the opposite one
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

/**
 * @brief CalcInfieldRanks for the outfielders
 *
 * @param rPos Position
 */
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

        // From 0 for the same direction to 2 for the opposite one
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

/**
 * @brief Finds the fielder with a position number
 */
RPBsbFielder* RPBsbFielderManager::FindFielder(int position) const {
    for (int i = 0; i < cFielderNum; i++) {
        RPBsbFielder* pFielder = mpFielders[i];
        if (position == pFielder->mPosition) {
            return pFielder;
        }
    }

    return NULL;
}

/**
 * @brief Gives the infielders and the outfielders their rank in the group
 */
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
