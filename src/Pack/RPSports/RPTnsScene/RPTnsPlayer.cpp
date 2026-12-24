#include <Pack/RPGraphics.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRacket.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// Sounds of the players: from the speaker of the remote, from the TV, and from
// the TV for a CPU. The unsigned type picks the overload of startSound.
static const unsigned int SOUND_SERVE_REMOTE = 2;
static const unsigned int SOUND_SERVE_TV = 3;
static const unsigned int SOUND_SERVE_CPU = 4;
static const unsigned int SOUND_FAST_SERVE_REMOTE = 5;
static const unsigned int SOUND_FAST_SERVE_TV = 6;
static const unsigned int SOUND_FAST_SERVE_CPU = 7;
static const unsigned int SOUND_HIT_REMOTE = 8;
static const unsigned int SOUND_HIT_TV = 9;
static const unsigned int SOUND_HIT_CPU = 10;
static const unsigned int SOUND_TOSS_REMOTE = 14;
static const unsigned int SOUND_TOSS_TV = 15;
static const unsigned int SOUND_TOSS_CPU = 16;

//! Abilities at the levels 0, 1 and 2. SetLevel interpolates between them
static const RPTnsPlayer::Ability ABILITIES[] = {
    {0.0f, 0.4f, 0.4f, 0.6f, 0.4f, 0.6f, 0.4f, 0.0f, 0.0f, 0.2f, 0.8f, 0.7f,
     0.0f, 1.0f},
    {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.6f, 0.8f, 0.5f,
     1.0f, 0.5f},
    {2.0f, 2.0f, 2.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.3f,
     1.0f, 0.0f},
};

//! Direction of the light for the shadows of the players
static nw4r::math::VEC3 sShadowDir(-0.14892f, -0.36767f, -0.40429f);
//! Offset of the effects from the player
static nw4r::math::VEC3 sEffectOffset(0.0f, 0.0f, 0.0f);

static inline RPTnsRuleBase* GetRule() {
    return RPTnsMain::GetInstance()->GetSequenceManager()->GetRule();
}

static inline RPTnsCameraBase* GetCamera(int view) {
    return RPTnsMain::GetInstance()
        ->GetDrawManager()
        ->GetCameraManager(view)
        ->mpCurrent;
}

/**
 * @brief Plays a sound of this player
 *
 * @param volume Volume (0-1)
 */
inline void RPTnsPlayer::PlaySound(u32 id, f32 volume) {
    mpSoundObject->PlayPlayer(id, mIndex, volume);
}

/**
 * @brief Copies the position and the orientation from the movement
 */
inline void RPTnsPlayer::UpdatePose() {
    Mirror(&mPos, &mpMove->mPos);
    Mirror(&mDir.x, &mpMove->mDir.x);
    Mirror(&mDir.y, &mpMove->mDir.y);
    Mirror(&mDir.z, &mpMove->mDir.z);
}

/**
 * @brief Destructor
 */
RPTnsPlayer::~RPTnsPlayer() {}

/**
 * @brief Constructor
 *
 * @param index Player number (0-3)
 */
RPTnsPlayer::RPTnsPlayer(int index)
    : mDataIndex(0),
      mCtrlKind(0),
      mMoveKind(0) {
    mpSoundObject = new RPTnsSound();
    mpAvatar = NULL;
    mpMove = NULL;
    mpCtrl = NULL;
    mpSwing = NULL;
    mpData = NULL;
    mIndex = index;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mAbility = ABILITIES[1];
    mpBalls = new RPTnsQueue<RPTnsBall*>(cBallNum);

    mpShadow = new RPGrpShadowTexture(0x80, 1, 0x80);
    mpShadow->InitList();
    mpShadow->SHORT_0x70 |= 2;
    mpShadow->VEC_0x78 = sShadowDir;
    RPGrpModelManager::GetCurrent()
        ->GetModelScene(0)
        ->GetDrawPathManager()
        ->GetDrawPathShadowTexture()
        ->SetTexture(static_cast<u8>(mIndex), mpShadow);

    mDataIndex = 0;
    mCtrlKind = 0;
    mMoveKind = 0;
    mpBodyRecord = NULL;
    mpHeadRecord = NULL;
    mpRacket = new RPTnsRacket();
    mpFaceChanger = new RPSportsFaceChanger();

    const char* pNames[] = {"Tns_ply_good_blue",   "Tns_ply_good_red",
                            "Tns_ply_good_green",  "Tns_ply_good_yellow",
                            "Tns_ply_good_cpu",    "Tns_ply_miss01"};
    int i = cEffectNum - 1;
    do {
        mpEffects[i][0] = new RPSysEffect(pNames[i], 1, 0);
        mpEffects[i][1] = new RPSysEffect(pNames[i], 2, 0);
    } while (--i >= 0);
}

void RPTnsPlayer::LoadResource() {
    mpRacket->LoadResource();
}

/**
 * @brief Creates the records of the body, the head and the racket for the
 * replay
 *
 * @param frames Length of the records
 */
void RPTnsPlayer::CreateRecord(u16 frames, RPGrpModel* pBodyModel,
                               RPGrpModel* pHeadModel) {
    mpBodyRecord = new RPGrpModelRecord(frames, pBodyModel);
    mpBodyRecord->Clear();
    mpHeadRecord = new RPGrpModelRecord(frames, pHeadModel);
    mpHeadRecord->Clear();
    mpRacket->mpModel->CreateRecord(frames);
    mpRacket->mpModel->GetRecord()->Clear();
}

/**
 * @brief Makes the player active, without a ball and with the abilities of
 * level 1
 *
 * @details The player also gets the start position of its movement.
 */
void RPTnsPlayer::Reset() {
    mSide = ESide_None;
    mIsActive = TRUE;
    mState = EState_None;
    mpBalls->Clear();
    mpTossBall = NULL;
    mpLastBall = NULL;
    mpMove->OnStartPoint();
    UpdatePose();
    mFlags = EFlag_CanToss;
    SetLevel(1.0f);
}

/**
 * @brief Prepares the player for a new point
 *
 * @details It forgets the balls and goes to its start position. Only the server
 * gets EState_Serve.
 */
void RPTnsPlayer::StartPoint() {
    mpBalls->Clear();
    mpTossBall = NULL;
    mpLastBall = NULL;
    mpMove->OnStartPoint();
    UpdatePose();
    mpCtrl->OnStartPoint();

    if (GetRule()->IsServer(mIndex)) {
        mState = EState_Serve;
    } else {
        mState = EState_Rally;
    }

    StopEffect();
}

/**
 * @brief Puts the player at its position for the end of the match
 */
void RPTnsPlayer::StartGameSet() {
    RPTnsMain::GetInstance()->GetPlayerManager()->SetMove(
        mIndex, RPTnsPlayerManager::EMove_GameSet);
    mpMove->OnStartPoint();
    UpdatePose();
    mState = EState_None;
}

/**
 * @brief Picks the level of the abilities at the start of a match
 *
 * @details The level is 1 for a human, and for everyone on a split screen. When
 * only CPUs play, it is random (0.8-1.2). Otherwise a CPU follows the player at
 * its place (baseline or net) in the other team: twice the difficulty of a
 * human, or 1 when that is a CPU too.
 */
void RPTnsPlayer::UpdateLevel() {
    if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        SetLevel(1.0f);
        return;
    }

    if (RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
        SetLevel(1.0f);
        return;
    }

    // This player is not a human, so only the others need a test
    BOOL isAllCpu = TRUE;
    int i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        if (i != mIndex &&
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i)
                    ->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            isAllCpu = FALSE;
            break;
        }
    } while (--i >= 0);

    if (isAllCpu) {
        SetLevel(1.0f + 0.2f * RPUtlRand::RandSignedF());
        return;
    }

    RPTnsPlayer* pOpponent =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(
            GetRule()->GetOpponent(mIndex));
    if (pOpponent->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        f32 difficulty = pOpponent->mpData->mDifficulty;
        SetLevel(2.0f * difficulty);
    } else {
        SetLevel(1.0f);
    }
}

/**
 * @brief Converts a vector from the court to the player's own half, or back
 *
 * @details At the far end of the court this turns it by half a turn. At the
 * near end both are the same. pOut and pIn can be the same vector.
 */
void RPTnsPlayer::Mirror(nw4r::math::VEC3* pOut,
                         const nw4r::math::VEC3* pIn) const {
    if (GetRule()->GetPosition(mIndex) & 1) {
        pOut->x = -pIn->x;
        pOut->y = pIn->y;
        pOut->z = -pIn->z;
    } else {
        pOut->x = pIn->x;
        pOut->y = pIn->y;
        pOut->z = pIn->z;
    }
}

/**
 * @brief Updates the player once per frame, before the ball steps
 */
void RPTnsPlayer::PreCalc() {
    mpCtrl->PreCalc();
    mpSwing->PreCalc();
    mpMove->PreCalc();
    mpAvatar->PreCalc();
}

/**
 * @brief Updates the player for one ball step
 */
void RPTnsPlayer::SubCalc() {
    mpCtrl->SubCalc();
    mpMove->SubCalc();
    mpSwing->SubCalc();
    mpAvatar->SubCalc();
}

/**
 * @brief Updates the player once per frame, after the ball steps
 *
 * @details It places the avatar, the sound and the effects at the position of
 * the movement. The effects are turned to the end where the camera of their
 * view is, and grow with the distance to keep their size on the screen.
 */
void RPTnsPlayer::Calc() {
    mpCtrl->Calc();
    mpSwing->Calc();
    mpMove->Calc();
    UpdatePose();

    // The avatar leans around a point 5 units above the feet
    mAvatarPos.x = mPos.x - 5.0f * mDir.y.x;
    mAvatarPos.y = 5.0f + mPos.y - 5.0f * mDir.y.y;
    mAvatarPos.z = mPos.z - 5.0f * mDir.y.z;
    mpAvatar->mPos = mAvatarPos;
    mpAvatar->mDir = mDir;
    mpAvatar->Calc();

    mpSoundObject->set3DPosition(mPos);

    int i = cViewNum - 1;
    do {
        RPTnsCameraBase* pCamera = GetCamera(i);

        // Turn the effects around when the camera looks from the far end
        nw4r::math::MTX34 mtx;
        RPUtlDir dir = RPUtlDirMath::DIR_IDENTITY;
        if (pCamera->mDir.x.x < 0.0f) {
            dir.z.z = -1.0f;
            dir.x.x = -1.0f;
        }

        nw4r::math::VEC3 pos;
        nw4r::math::VEC3Add(&pos, &mPos, &sEffectOffset);
        RPUtlDirMath::MakeMtx(&mtx, pos, dir);

        nw4r::math::VEC3 diff;
        nw4r::math::VEC3Sub(&diff, &pCamera->mPos, &mPos);
        f32 depth = diff.x * pCamera->mDir.z.x + diff.y * pCamera->mDir.z.y +
                    diff.z * pCamera->mDir.z.z;

        // Is the player at the end that is far from this camera?
        BOOL isFar = FALSE;
        if (GetRule()->GetPosition(mIndex) & 1) {
            isFar = TRUE;
        }
        if (pCamera->mDir.x.x < 0.0f) {
            isFar ^= TRUE;
        }

        f32 rate = isFar ? 0.03f : 0.04f;
        f32 size = depth * (rate * nw4r::math::TanDeg(0.5f * pCamera->mFovy));
        nw4r::math::VEC3 scale(size, size, size);

        int j = cEffectNum - 1;
        do {
            mpEffects[j][i]->setLocalScale(scale);
            mpEffects[j][i]->setMtx(mtx);
            mpEffects[j][i]->update();
        } while (--j >= 0);
    } while (--i >= 0);
}

void RPTnsPlayer::CalcModel() {
    if (!(mFlags & EFlag_Hide)) {
        mpAvatar->Entry();
    }
}

/**
 * @brief Draws the shadow texture on the ground below the model
 */
void RPTnsPlayer::DrawShadow() {
    if (mFlags & EFlag_Hide) {
        return;
    }

    static const GXColor color = {0x80, 0x80, 0xAA, 0x00};

    nw4r::math::VEC3 scale(100.0f, 1.0f, 100.0f);
    nw4r::math::VEC3 pos = mpAvatar->mViewPos;
    pos.y = 0.1f; // Just above the ground

    nw4r::math::MTX34 mtx;
    RPUtlDirMath::MakeMtx(&mtx, pos, RPUtlDirMath::DIR_IDENTITY, scale);
    mpShadow->DrawQuad(mtx, color);
}

/**
 * @brief Gets the position in the player's own half
 *
 * @details mPos is the one on the court. It is updated once per frame.
 */
const nw4r::math::VEC3* RPTnsPlayer::GetPos() const {
    return &mpMove->mPos;
}

/**
 * @brief Gets the velocity in the player's own half, per ball step
 */
const nw4r::math::VEC3* RPTnsPlayer::GetVelocity() const {
    return &mpMove->mVelocity;
}

/**
 * @brief Gets the team: 0 for the players 0 and 2, 1 for the others
 *
 * @details It is the same as the end of the court, because the teams never
 * change ends.
 */
int RPTnsPlayer::GetTeam() const {
    return GetRule()->mIsCourtChanged ^ (GetRule()->GetPosition(mIndex) & 1);
}

/**
 * @brief Gets the end of the court: 0 for the near one, 1 for the far one
 */
int RPTnsPlayer::GetCourtEnd() const {
    return GetRule()->GetPosition(mIndex) & 1;
}

/**
 * @brief Gets the place in the team: 0 at the baseline, 2 at the net
 */
int RPTnsPlayer::GetFormation() const {
    return GetRule()->GetPosition(mIndex) & 2;
}

RPTnsPlayer* RPTnsPlayer::GetPartner() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 2);
}

RPTnsPlayer* RPTnsPlayer::GetOpponent0() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 1);
}

RPTnsPlayer* RPTnsPlayer::GetOpponent1() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 3);
}

/**
 * @brief Starts a swing, and finds out right away whether it will hit a ball
 *
 * @param type RPTnsSwing::EState
 */
void RPTnsPlayer::Swing(int type) {
    mpSwing->Start(type);
    mpMove->OnSwing();

    RPTnsBall* pBall = mpSwing->FindHit();
    if (pBall != NULL) {
        mpCtrl->OnSwing(pBall);
        pBall->mSwingType = type;
    }

    mpAvatar->OnSwing(type);
}

/**
 * @brief Tosses a new ball for a serve
 *
 * @details The ball starts in front of the player, at the side of the racket.
 * The racket cannot hit it before the next swing starts.
 *
 * @param power Strength (0-1)
 * @return Whether a ball was tossed. The player can only toss one at a time,
 * and only with EFlag_CanToss
 */
BOOL RPTnsPlayer::Toss(f32 power) {
    if (!(mFlags & EFlag_CanToss)) {
        return FALSE;
    }
    if (mpTossBall != NULL) {
        return FALSE;
    }

    f32 side = mpData->mHand ? -5.0f : 5.0f;
    nw4r::math::VEC3 pos;
    pos.x = mpMove->mPos.x - side * mpMove->mDir.x.x;
    pos.y = 5.0f + mpMove->mPos.y;
    pos.z = 2.0f * mpMove->mDir.z.z + mpMove->mPos.z;
    Mirror(&pos, &pos);

    RPTnsBall* pBall = RPTnsMain::GetInstance()->GetBallManager()->CreateBall();
    if (pBall == NULL) {
        return FALSE;
    }

    GetRule()->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Toss);
    RPTnsMain::GetInstance()->GetPlayerManager()->AddBall(pBall);
    mpTossBall = pBall;
    pBall->Toss(&pos, power);
    mpAvatar->OnToss();
    mpSwing->DisableHit();

    if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        mpSoundObject->setRemoteFlag(mpData->GetChannelMask());
        mpSoundObject->startSound(SOUND_TOSS_REMOTE, 0);
        mpSoundObject->startSound(SOUND_TOSS_TV, 0);
    } else {
        mpSoundObject->startSound(SOUND_TOSS_CPU, 0);
    }
    return TRUE;
}

/**
 * @brief Tests whether the player's team has to hit the next ball
 */
BOOL RPTnsPlayer::IsTurn() const {
    return GetRule()->mTurnTeam == GetTeam();
}

/**
 * @brief Hits a ball, as a serve or a normal shot
 *
 * @details The control sets the new velocity of the ball. Then the rule, the
 * opponents, the partner and the movement of this player hear about the shot.
 */
void RPTnsPlayer::Shot(RPTnsBall* pBall) {
    if (mState == EState_Serve) {
        mpCtrl->OnServe(pBall);
        GetRule()->NotifyShot(this, FALSE);
        GetRule()->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Serve);

        u32 remote;
        u32 tv;
        u32 cpu;
        if (pBall->mFlags & RPTnsBall::EFlag_FastServe) {
            remote = SOUND_FAST_SERVE_REMOTE;
            tv = SOUND_FAST_SERVE_TV;
            cpu = SOUND_FAST_SERVE_CPU;
        } else {
            remote = SOUND_SERVE_REMOTE;
            tv = SOUND_SERVE_TV;
            cpu = SOUND_SERVE_CPU;
        }

        if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            mpSoundObject->setRemoteFlag(mpData->GetChannelMask());
            PlaySound(remote, pBall->mSpeedRate);
            PlaySound(tv, pBall->mSpeedRate);
        } else {
            PlaySound(cpu, pBall->mSpeedRate);
        }
    } else {
        mpCtrl->OnHit(pBall);
        GetRule()->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Hit);

        if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            PlaySound(SOUND_HIT_REMOTE, pBall->mSpeedRate);
            PlaySound(SOUND_HIT_TV, pBall->mSpeedRate);
        } else {
            PlaySound(SOUND_HIT_CPU, pBall->mSpeedRate);
        }
    }

    // The ball flies to the other end
    pBall->mpPredict->Calc(pBall, !GetCourtEnd());

    int enemy0 = mIndex ^ 1;
    int enemy1 = mIndex ^ 3;
    RPTnsPlayerManager* pManager = RPTnsMain::GetInstance()->GetPlayerManager();
    RPTnsPlayer* pEnemy0 = pManager->GetPlayer(enemy0);
    RPTnsPlayer* pEnemy1 = pManager->GetPlayer(enemy1);
    pEnemy0->mpMove->OnEnemyShot(pBall);
    pEnemy0->mpCtrl->OnEnemyShot();
    pEnemy1->mpMove->OnEnemyShot(pBall);
    pEnemy1->mpCtrl->OnEnemyShot();
    GetPartner()->mpMove->OnTeamShot(pBall);
    mpMove->OnTeamShot(pBall);

    GetRule()->NotifyShot(this, TRUE);
}

/**
 * @brief Predicts the path of a ball again when its spin changed after the
 * shot, and tells this player and the opponents
 */
void RPTnsPlayer::UpdateBallPath(RPTnsBall* pBall) {
    pBall->mpPredict->Calc(pBall, !GetCourtEnd());
    mpMove->OnTeamBallPath(pBall);
    GetOpponent0()->mpMove->OnEnemyBallPath(pBall);
    GetOpponent1()->mpMove->OnEnemyBallPath(pBall);
}

void RPTnsPlayer::SetMoveMode(int mode) {
    mpMove->SetMode(mode);
}

void RPTnsPlayer::AddBall(RPTnsBall* pBall) {
    mpBalls->PushUnique(pBall);
}

/**
 * @brief Takes a ball off the list of the balls to hit
 *
 * @param isKeep TRUE to look at the ball until the next one comes. FALSE to
 * forget it, because it goes back to the pool
 */
void RPTnsPlayer::RemoveBall(RPTnsBall* pBall, BOOL isKeep) {
    if (isKeep) {
        if (mpBalls->Remove(pBall)) {
            mpLastBall = pBall;
        }
    } else {
        mpBalls->Remove(pBall);
        if (mpLastBall == pBall) {
            mpLastBall = NULL;
        }
    }

    if (mpTossBall == pBall) {
        mpTossBall = NULL;
    }
}

void RPTnsPlayer::SaveState() {
    mpMove->SaveState();
    mpSwing->SaveState();
}

void RPTnsPlayer::RestoreState() {
    mpMove->LoadState();
    mpSwing->RestoreState();
}

void RPTnsPlayer::MoveStep(int isReal) {
    mpMove->Step(isReal);
}

int RPTnsPlayer::GetMoveSide() const {
    return mpMove->GetSide();
}

/**
 * @brief Gets the ball that matters to the player now
 *
 * @return The ball that this player tossed, else the next one to hit, else the
 * last one, else NULL
 */
RPTnsBall* RPTnsPlayer::GetBall() const {
    if (mpTossBall != NULL) {
        return mpTossBall;
    }

    RPTnsBall* pBall = mpBalls->Front();
    if (pBall != NULL) {
        return pBall;
    }

    if (mpLastBall != NULL) {
        return mpLastBall;
    }
    return NULL;
}

/**
 * @brief Gets the position of GetBall on the court, or zero if there is none
 */
const nw4r::math::VEC3* RPTnsPlayer::GetBallPos() const {
    RPTnsBall* pBall = GetBall();
    if (pBall != NULL) {
        return &pBall->mPos;
    }
    return &RPUtlDirMath::VEC3_ZERO;
}

void RPTnsPlayer::SetAvatar(RPTnsAvatarBase* pAvatar) {
    mpAvatar = pAvatar;
    pAvatar->mpPlayer = this;
    mpAvatar->OnSetPlayer();
}

void RPTnsPlayer::SetCtrl(RPTnsCtrl* pCtrl) {
    mpCtrl = pCtrl;
    pCtrl->mpPlayer = this;
}

void RPTnsPlayer::SetSwing(RPTnsSwing* pSwing) {
    mpSwing = pSwing;
    pSwing->mpPlayer = this;
}

void RPTnsPlayer::SetMove(RPTnsPlayerMoveBase* pMove) {
    mpMove = pMove;
    pMove->mpPlayer = this;
}

/**
 * @brief Sets the abilities for a level
 *
 * @details A match only calls this at its start. The heights of the shots of a
 * CPU then stay the same when it changes places with its partner.
 *
 * @param level 0-2. ABILITIES is interpolated between two whole levels
 */
void RPTnsPlayer::SetLevel(f32 level) {
    const Ability* pHigh;
    const Ability* pLow;
    f32 s;
    f32 t;
    if (level >= 1.0f) {
        t = level - 1.0f;
        pHigh = &ABILITIES[2];
        pLow = &ABILITIES[1];
    } else {
        t = level;
        pHigh = &ABILITIES[1];
        pLow = &ABILITIES[0];
    }

    s = 1.0f - t;
    mAbility.level = level;
    mAbility.walkSpeed = pLow->walkSpeed * s + pHigh->walkSpeed * t;
    mAbility.dashSpeed = pLow->dashSpeed * s + pHigh->dashSpeed * t;
    mAbility.powerMax = pLow->powerMax * s + pHigh->powerMax * t;
    mAbility.powerMin = pLow->powerMin * s + pHigh->powerMin * t;

    if (mCtrlKind == RPTnsPlayerManager::ECtrl_Cpu && GetFormation()) {
        mAbility.heightMax =
            pLow->netHeightMax * s + pHigh->netHeightMax * t;
        mAbility.heightMin =
            pLow->netHeightMin * s + pHigh->netHeightMin * t;
    } else {
        mAbility.heightMax = pLow->heightMax * s + pHigh->heightMax * t;
        mAbility.heightMin = pLow->heightMin * s + pHigh->heightMin * t;
    }

    mAbility.spinMax = pLow->spinMax * s + pHigh->spinMax * t;
    mAbility.spinMin = pLow->spinMin * s + pHigh->spinMin * t;
    mAbility.chaseRate = pLow->chaseRate * s + pHigh->chaseRate * t;
    mAbility.returnRate = pLow->returnRate * s + pHigh->returnRate * t;
    mAbility.delayMax = pLow->delayMax * s + pHigh->delayMax * t;
}

/**
 * @brief Starts the effect at the end of a point
 *
 * @param isGood Whether the team of this player won the point
 */
void RPTnsPlayer::StartEffect(BOOL isGood) {
    int effect;
    if (!isGood) {
        effect = EEffect_Miss;
    } else {
        effect = mpData->GetChannel() >= 0 ? mpData->mPlayer : EEffect_Cpu;
    }

    mpEffects[effect][0]->create();
    mpEffects[effect][1]->create();
}

void RPTnsPlayer::StopEffect() {
    int i = cEffectNum - 1;
    do {
        mpEffects[i][0]->forceKill();
        mpEffects[i][1]->forceKill();
    } while (--i >= 0);
}
