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
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// TODO: use RPTnsSwing.h
class RPTnsSwing {
public:
    void OnToss();
    RPTnsBall* FindBall();
    void Load();
    void Save();
    void Start(int type);
    void Calc();
    void SubCalc();
    void PreCalc();

public:
    u8 unk0[0x4];
    RPTnsPlayer* mpPlayer; // at 0x4
};

// TODO: use RPTnsRacket.h
class RPTnsRacket {
public:
    RPTnsRacket();
    void LoadResource();

public:
    u8 unk0[0x4];
    RPGrpModel* mpModel; // at 0x4
    u8 unk8[0x5C - 0x8];
};

// Sounds of the players. The unsigned type picks the overload of startSound.
static const unsigned int SOUND_SERVE_REMOTE0 = 2;
static const unsigned int SOUND_SERVE_REMOTE1 = 3;
static const unsigned int SOUND_SERVE_CPU = 4;
static const unsigned int SOUND_FAST_SERVE_REMOTE0 = 5;
static const unsigned int SOUND_FAST_SERVE_REMOTE1 = 6;
static const unsigned int SOUND_FAST_SERVE_CPU = 7;
static const unsigned int SOUND_HIT_REMOTE0 = 8;
static const unsigned int SOUND_HIT_REMOTE1 = 9;
static const unsigned int SOUND_HIT_CPU = 10;
static const unsigned int SOUND_TOSS_REMOTE0 = 14;
static const unsigned int SOUND_TOSS_REMOTE1 = 15;
static const unsigned int SOUND_TOSS_CPU = 16;

// The abilities at level 0, 1 and 2
static const RPTnsPlayer::Ability ABILITIES[] = {
    {0.0f, 0.4f, 0.4f, 0.6f, 0.4f, 0.6f, 0.4f, 0.0f, 0.0f, 0.2f, 0.8f, 0.7f,
     0.0f, 1.0f},
    {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.6f, 0.8f, 0.5f,
     1.0f, 0.5f},
    {2.0f, 2.0f, 2.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.3f,
     1.0f, 0.0f},
};

// Direction of the light for the shadows of the players
static nw4r::math::VEC3 sShadowDir(-0.14892f, -0.36767f, -0.40429f);
// Offset of the effects from the player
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
 * @param index Player number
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
    mpRecord0 = NULL;
    mpRecord1 = NULL;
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

void RPTnsPlayer::CreateRecord(u16 frames, RPGrpModel* pModel0,
                               RPGrpModel* pModel1) {
    mpRecord0 = new RPGrpModelRecord(frames, pModel0);
    mpRecord0->Clear();
    mpRecord1 = new RPGrpModelRecord(frames, pModel1);
    mpRecord1->Clear();
    mpRacket->mpModel->CreateRecord(frames);
    mpRacket->mpModel->GetRecord()->Clear();
}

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

void RPTnsPlayer::StartGameSet() {
    RPTnsMain::GetInstance()->GetPlayerManager()->SetMove(
        mIndex, RPTnsPlayerManager::EMove_GameSet);
    mpMove->OnStartPoint();
    UpdatePose();
    mState = EState_None;
}

void RPTnsPlayer::UpdateLevel() {
    if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        SetLevel(1.0f);
        return;
    }

    if (RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
        SetLevel(1.0f);
        return;
    }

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
        RPUtlRand::NextLcg();
        RPUtlRand::NextLfsr();
        u32 rand = RPUtlRand::sLcgState ^ RPUtlRand::sLfsrState;
        SetLevel(1.0f + 0.2f * (static_cast<f32>(
                                    static_cast<int>(rand >> 1 & 0x7FFF) -
                                    0x4000) /
                                16383.0f));
        return;
    }

    RPTnsPlayer* pOpponent =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(
            GetRule()->GetOpponent(mIndex));
    if (pOpponent->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        f32 level = 2.0f * pOpponent->mpData->mDifficulty;
        SetLevel(level);
    } else {
        SetLevel(1.0f);
    }
}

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

void RPTnsPlayer::PreCalc() {
    mpCtrl->PreCalc();
    mpSwing->PreCalc();
    mpMove->PreCalc();
    mpAvatar->PreCalc();
}

void RPTnsPlayer::SubCalc() {
    mpCtrl->SubCalc();
    mpMove->SubCalc();
    mpSwing->SubCalc();
    mpAvatar->SubCalc();
}

void RPTnsPlayer::Calc() {
    mpCtrl->Calc();
    mpSwing->Calc();
    mpMove->Calc();
    UpdatePose();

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

        nw4r::math::MTX34 mtx;
        RPUtlDir dir = RPUtlDirMath::DIR_IDENTITY;
        if (pCamera->mDir.x.x < 0.0f) {
            dir.x.x = dir.z.z = -1.0f;
        }

        nw4r::math::VEC3 pos;
        nw4r::math::VEC3Add(&pos, &mPos, &sEffectOffset);
        RPUtlDirMath::MakeMtx(&mtx, pos, dir);

        nw4r::math::VEC3 diff;
        nw4r::math::VEC3Sub(&diff, &pCamera->mPos, &mPos);
        f32 depth = diff.x * pCamera->mDir.z.x + diff.y * pCamera->mDir.z.y +
                    diff.z * pCamera->mDir.z.z;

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

void RPTnsPlayer::DrawShadow() {
    if (mFlags & EFlag_Hide) {
        return;
    }

    static const GXColor color = {0x80, 0x80, 0xAA, 0x00};

    nw4r::math::VEC3 scale(100.0f, 1.0f, 100.0f);
    nw4r::math::VEC3 pos = mpAvatar->unk3C;
    pos.y = 0.1f;

    nw4r::math::MTX34 mtx;
    RPUtlDirMath::MakeMtx(&mtx, pos, RPUtlDirMath::DIR_IDENTITY, scale);
    mpShadow->DrawQuad(mtx, color);
}

const nw4r::math::VEC3* RPTnsPlayer::GetPos() const {
    return &mpMove->mPos;
}

const nw4r::math::VEC3* RPTnsPlayer::GetVelocity() const {
    return &mpMove->mVelocity;
}

int RPTnsPlayer::GetTeam() const {
    return GetRule()->mIsCourtChanged ^ (GetRule()->GetPosition(mIndex) & 1);
}

int RPTnsPlayer::GetCourtEnd() const {
    return GetRule()->GetPosition(mIndex) & 1;
}

int RPTnsPlayer::GetFormation() const {
    return GetRule()->GetPosition(mIndex) & 2;
}

RPTnsPlayer* RPTnsPlayer::GetPlayerXor2() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 2);
}

RPTnsPlayer* RPTnsPlayer::GetPlayerXor1() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 1);
}

RPTnsPlayer* RPTnsPlayer::GetPlayerXor3() const {
    return RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mIndex ^ 3);
}

void RPTnsPlayer::Swing(int type) {
    mpSwing->Start(type);
    mpMove->OnSwing();

    RPTnsBall* pBall = mpSwing->FindBall();
    if (pBall != NULL) {
        mpCtrl->OnSwing(pBall);
        pBall->unk1EC = type;
    }

    mpAvatar->OnSwing(type);
}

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

    GetRule()->NotifyBallEvent(pBall, 9);
    RPTnsMain::GetInstance()->GetPlayerManager()->AddBall(pBall);
    mpTossBall = pBall;
    pBall->Toss(&pos, power);
    mpAvatar->VF_0x20();
    mpSwing->OnToss();

    if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        mpSoundObject->setRemoteFlag(mpData->GetChannelMask());
        mpSoundObject->startSound(SOUND_TOSS_REMOTE0, 0);
        mpSoundObject->startSound(SOUND_TOSS_REMOTE1, 0);
    } else {
        mpSoundObject->startSound(SOUND_TOSS_CPU, 0);
    }
    return TRUE;
}

BOOL RPTnsPlayer::IsTurn() const {
    return GetRule()->unk10 == GetTeam();
}

void RPTnsPlayer::Shot(RPTnsBall* pBall) {
    if (mState == EState_Serve) {
        mpCtrl->OnServe(pBall);
        GetRule()->NotifyShot(this, FALSE);
        GetRule()->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Serve);

        u32 remote0;
        u32 remote1;
        u32 cpu;
        if (pBall->mFlags & RPTnsBall::EFlag_FastServe) {
            remote0 = SOUND_FAST_SERVE_REMOTE0;
            remote1 = SOUND_FAST_SERVE_REMOTE1;
            cpu = SOUND_FAST_SERVE_CPU;
        } else {
            remote0 = SOUND_SERVE_REMOTE0;
            remote1 = SOUND_SERVE_REMOTE1;
            cpu = SOUND_SERVE_CPU;
        }

        if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            mpSoundObject->setRemoteFlag(mpData->GetChannelMask());
            PlaySound(remote0, pBall->mSpeedRate);
            PlaySound(remote1, pBall->mSpeedRate);
        } else {
            PlaySound(cpu, pBall->mSpeedRate);
        }
    } else {
        mpCtrl->OnHit(pBall);
        GetRule()->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Hit);

        if (mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            PlaySound(SOUND_HIT_REMOTE0, pBall->mSpeedRate);
            PlaySound(SOUND_HIT_REMOTE1, pBall->mSpeedRate);
        } else {
            PlaySound(SOUND_HIT_CPU, pBall->mSpeedRate);
        }
    }

    pBall->mpPredict->Calc(pBall, !GetCourtEnd());

    int enemy0 = mIndex ^ 1;
    int enemy1 = mIndex ^ 3;
    RPTnsPlayerManager* pManager = RPTnsMain::GetInstance()->GetPlayerManager();
    RPTnsPlayer* pEnemy0 = pManager->GetPlayer(enemy0);
    RPTnsPlayer* pEnemy1 = pManager->GetPlayer(enemy1);
    pEnemy0->mpMove->OnEnemyShot(pBall);
    pEnemy0->mpCtrl->OnEnemyShot(pBall);
    pEnemy1->mpMove->OnEnemyShot(pBall);
    pEnemy1->mpCtrl->OnEnemyShot(pBall);
    GetPlayerXor2()->mpMove->OnTeamShot(pBall);
    mpMove->OnTeamShot(pBall);

    GetRule()->NotifyShot(this, TRUE);
}

void RPTnsPlayer::UpdateBallPath(RPTnsBall* pBall) {
    pBall->mpPredict->Calc(pBall, !GetCourtEnd());
    mpMove->OnTeamBallPath(pBall);
    GetPlayerXor1()->mpMove->OnEnemyBallPath(pBall);
    GetPlayerXor3()->mpMove->OnEnemyBallPath(pBall);
}

void RPTnsPlayer::SetMoveMode(int mode) {
    mpMove->VF_0x44(mode);
}

void RPTnsPlayer::AddBall(RPTnsBall* pBall) {
    mpBalls->PushUnique(pBall);
}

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
    mpMove->VF_0x2C();
    mpSwing->Save();
}

void RPTnsPlayer::RestoreState() {
    mpMove->VF_0x30();
    mpSwing->Load();
}

void RPTnsPlayer::MoveStep(int arg0) {
    mpMove->VF_0x24(arg0);
}

int RPTnsPlayer::GetMoveSide() const {
    return mpMove->VF_0x40();
}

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
        mAbility.angleMax = pLow->formationAngleMax * s + pHigh->formationAngleMax * t;
        mAbility.angleMin = pLow->formationAngleMin * s + pHigh->formationAngleMin * t;
    } else {
        mAbility.angleMax = pLow->angleMax * s + pHigh->angleMax * t;
        mAbility.angleMin = pLow->angleMin * s + pHigh->angleMin * t;
    }

    mAbility.spinMax = pLow->spinMax * s + pHigh->spinMax * t;
    mAbility.spinMin = pLow->spinMin * s + pHigh->spinMin * t;
    mAbility.reach = pLow->reach * s + pHigh->reach * t;
    mAbility.returnSpeed =
        pLow->returnSpeed * s + pHigh->returnSpeed * t;
    mAbility.timing = pLow->timing * s + pHigh->timing * t;
}

void RPTnsPlayer::StartEffect(BOOL isGood) {
    int effect;
    if (!isGood) {
        effect = 5;
    } else {
        effect = mpData->GetChannel() >= 0 ? mpData->mPlayer : 4;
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
