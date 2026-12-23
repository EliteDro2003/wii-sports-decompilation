#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubIR.h>
#include <Pack/RPSports/RPGolScene/RPGolClubPT.h>
#include <Pack/RPSports/RPGolScene/RPGolClubSW.h>
#include <Pack/RPSports/RPGolScene/RPGolClubWD.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolRumble.h>
#include <Pack/RPSports/RPGolScene/RPGolSound.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <nw4r/math.h>
#include <nw4r/ut.h>

// TODO: These belong to other units that have no header yet.
extern "C" {
// RPGolPlayer
f32 fn_8029E6D8(const RPGolPlayer* pPlayer);
f32 fn_8029E760(const RPGolPlayer* pPlayer); // distance to the cup
// RPGolPlayerManager
void fn_802A2798(RPGolPlayerManager* pManager);
}

// TODO: Use the layout classes when their headers are mapped.
struct RPGolLayoutView {
    char unk0[0xC0];
    int ground; // at 0xC0
};
struct RPGolLayoutManagerView {
    char unk0[0xBC];
    RPGolLayoutView* pLayout; // at 0xBC
};

/**
 * @brief Parent of the rumble patterns in the debug menu
 */
class RPGolClubRumbleParent : public RPGolDebugObject {
public:
    RPGolClubRumbleParent() {}
    virtual ~RPGolClubRumbleParent() {} // at 0x8
};

static const char* sLargeModels[RPGolClubManager::EClub_Max] = {
    "glf_club_WD_L", "glf_club_IR_L", "glf_club_SW_L", "glf_club_PT_L"};
static const char* sModels[RPGolClubManager::EClub_Max] = {
    "glf_club_WD", "glf_club_IR", "glf_club_SW", "glf_club_PT"};

static const char* sLargeResource = "G3D/glf_culb_L.brres";
static const char* sResource = "G3D/glf_club.brres";

// NOTE: Not used, but the strings are in the original
static const char* sClubNames[RPGolClubManager::EClub_Max] = {"ＷＤ", "ＩＲ",
                                                              "ＳＷ", "ＰＴ"};

RPGolClubManager* RPGolClubManager::spInstance;

static inline BOOL IsGreenAttr(u16 attr) {
    return attr == 6 || attr == 10 || attr == 11;
}

static inline BOOL IsPuttAttr(u16 attr) {
    return IsGreenAttr(attr) || attr == 9;
}

static inline f32 Lerp(f32 t, f32 start, f32 end) {
    return start + (end - start) * t;
}

static inline f32 LerpClamp(f32 t, f32 start, f32 end) {
    return RPGolUtlInline::Clamp(Lerp(t, start, end), start, end);
}

/**
 * @brief Converts a number of the search to a shot power
 */
static inline f32 IndexToPower(int index) {
    return index / 256.0f;
}

inline void RPGolClubManager::UpdateLayout() {
    RPGolLayoutView* pLayout = reinterpret_cast<RPGolLayoutManagerView*>(
                                   RPGolLayoutManager::GetInstance())
                                   ->pLayout;
    if (mClub == EClub_PT) {
        if (IsGreenAttr(RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->mGroundAttr)) {
            pLayout->ground = 0;
        } else {
            pLayout->ground = 2;
        }
    } else if (mClub == EClub_WD) {
        pLayout->ground = 3;
    } else {
        pLayout->ground = 1;
    }
}

void RPGolClubManager::CreateInstance() {
    spInstance = new RPGolClubManager();
}

void RPGolClubManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolClubManager::RPGolClubManager() {
    mpClubs[EClub_WD] = new RPGolClubWD();
    mpClubs[EClub_IR] = new RPGolClubIR();
    mpClubs[EClub_SW] = new RPGolClubSW();
    mpClubs[EClub_PT] = new RPGolClubPT();
    mpHoleEffect = new RPSysEffect("Gol_rough_shot_hole", 0, 0);
    mpSound = new RPGolSound();
    mpSimBall = new RPGolBall(false);
    InitOrder();
}

RPGolClubManager::~RPGolClubManager() {}

void RPGolClubManager::LoadResource() {
    RPGrpHandle large = RPGolResourceManager::createModel(
        sLargeResource, RPGolResourceManager::EArchive_GameCommon);
    RPGrpHandle normal = RPGolResourceManager::createModel(
        sResource, RPGolResourceManager::EArchive_GameCommon);

    for (int i = 0; i < EClub_Max; i++) {
        RPGolModel* pModel1 = mpClubs[i]->GetModel1();
        RPGolModel* pModel2 = mpClubs[i]->GetModel2();
        pModel1->Construct(large, sLargeModels[i], 1, 0, 1, 0, 0, 1);
        pModel2->Construct(normal, sModels[i], 1, 0, 1, 0, 0, 1);
        pModel1->GetModel()->CreateBoundingInfo(1);
        pModel2->GetModel()->CreateBoundingInfo(1);
    }

    mpRumbles = new RPGolRumble[RUMBLE_NUM];
    RPGolClubRumbleParent* pParent = new RPGolClubRumbleParent();
    mpRumbles[0].Setup("**--****--****------------------", 20, pParent, "WD",
                       0);
    mpRumbles[1].Setup("**--****------------------------", 20, pParent,
                       "IR/SW (Fairway)", 0);
    mpRumbles[2].Setup("*****--***----------------------", 20, pParent,
                       "IR/SW (Rough)", 0);
    mpRumbles[3].Setup("*****---****--------------------", 20, pParent,
                       "IR/SW (Bunker)", 0);
    mpRumbles[4].Setup("**--***-------------------------", 20, pParent,
                       "PT ( 0%-25%)", 0);
    mpRumbles[5].Setup("**--***-------------------------", 20, pParent,
                       "PT (25%-50%)", 0);
    mpRumbles[6].Setup("**--****------------------------", 20, pParent,
                       "PT (50%-75%)", 0);
    mpRumbles[7].Setup("**--*****-----------------------", 20, pParent,
                       "PT (75%-100%)", 0);
    mpRumbles[8].Setup("***-------****-------****-------", 45, pParent, "Over",
                       0);
}

void RPGolClubManager::Reset() {
    mClub = EClub_WD;
    UpdateLayout();
}

/**
 * @brief Starts a sound effect, also from the controller of the current player
 */
static inline void StartSe(unsigned int id) {
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        id,
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
}

void RPGolClubManager::ChangeClub(BOOL next) {
    if (IsGreenAttr(RPGolPlayerManager::GetInstance()
                        ->GetCurrentPlayer()
                        ->mGroundAttr)) {
        StartSe(0x52);
        StartSe(0x53);
        return;
    }

    if (next) {
        if (mClub < EClub_PT) {
            mClub++;
            fn_802A2798(RPGolPlayerManager::GetInstance());
            ResetSearch();
            StartSe(0x50);
            StartSe(0x51);
        } else {
            StartSe(0x52);
            StartSe(0x53);
        }
    } else {
        if (mClub > EClub_WD) {
            mClub--;
            fn_802A2798(RPGolPlayerManager::GetInstance());
            ResetSearch();
            StartSe(0x50);
            StartSe(0x51);
        } else {
            StartSe(0x52);
            StartSe(0x53);
        }
    }

    UpdateLayout();
}

void RPGolClubManager::SetupShot() {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;

    if (IsPuttAttr(attr)) {
        mClub = EClub_PT;
    } else if (RPGolConfig::GetInstance()->IsNearpin()) {
        mClub = EClub_SW;
    } else {
        RPGolPlayer* pPlayer =
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

        // Shortest club that reaches the cup, or else the longest one
        f32 dist = fn_8029E760(pPlayer);
        f32 best = -dist;
        mClub = EClub_Max;

        for (int i = 0; i < EClub_Max; i++) {
            if (i == EClub_PT) {
                continue;
            }
            if (i == EClub_WD && attr == 3) {
                continue;
            }

            f32 reach = 9.144f * mpClubs[i]->GetMaxDistance();
            f32 diff = reach - dist;
            if (best < 0.0f) {
                if (diff > best) {
                    best = diff;
                    mClub = i;
                }
            } else if (diff > 0.0f && diff < best) {
                mClub = i;
                best = diff;
            }
        }

        if (mClub == EClub_Max) {
            mClub = EClub_SW;
        }
    }

    fn_802A2798(RPGolPlayerManager::GetInstance());
    UpdateLayout();
    mpHoleEffect->forceKill();
}

f32 RPGolClubManager::GetClubDistance() {
    return 9.144f * spInstance->GetClub()->GetDistance();
}

RPGolModel* RPGolClubManager::GetModel(BOOL next) {
    RPGolClubManager* pManager = spInstance;
    int club;
    if (next) {
        club = (pManager->mClub + 1) % EClub_Max;
    } else {
        club = pManager->mClub;
    }
    return pManager->mpClubs[club]->GetModel();
}

void RPGolClubManager::SetDrawGroup(int group) {
    GetClub()->GetModel()->GetModel()->SetDrawGroup(group);
}

void RPGolClubManager::SetSoundPosition(const RPGolVec3& rPos) {
    mpSound->set3DPosition(rPos);
}

void RPGolClubManager::StartPracticeSound(f32 power, u16 attr) {
    f32 volume = GetClub()->VF_0x20(power, attr);
    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);

    switch (GetClub()->GetType()) {
    case EClub_WD: {
        mpSound->fn_802B7770(7, volume);
        mpSound->fn_802B7770(8, volume);
        break;
    }
    case EClub_IR:
    case EClub_SW: {
        mpSound->fn_802B7770(9, volume);
        mpSound->fn_802B7770(10, volume);
        break;
    }
    case EClub_PT: {
        mpSound->fn_802B7770(11, volume);
        mpSound->fn_802B7770(12, volume);
        break;
    }
    }
}

void RPGolClubManager::StartShotEffect(f32 power, u16 attr, BOOL noSwing,
                                       BOOL noEffect) {
    int type = GetClub()->GetType();
    power = GetClub()->VF_0x24(power, attr);
    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);

    if (!noSwing) {
        switch (type) {
        case EClub_WD: {
            mpSound->fn_802B7770(1, power);
            mpSound->fn_802B7770(2, power);
            break;
        }
        case EClub_IR:
        case EClub_SW: {
            mpSound->fn_802B7770(3, power);
            mpSound->fn_802B7770(4, power);
            break;
        }
        case EClub_PT: {
            mpSound->fn_802B7770(5, power);
            mpSound->fn_802B7770(6, power);
            break;
        }
        }
    }

    if (!noSwing) {
        RPGolPlayer* pPlayer =
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
        u16 ground = pPlayer->mGroundAttr;
        EGG::CoreController* pController = pPlayer->GetController();

        switch (type) {
        case EClub_WD: {
            mpRumbles[0].Start(pController);
            break;
        }
        case EClub_IR:
        case EClub_SW: {
            if (ground == 2) {
                mpRumbles[2].Start(pController);
            } else if (ground == 3) {
                mpRumbles[3].Start(pController);
            } else {
                mpRumbles[1].Start(pController);
            }
            break;
        }
        case EClub_PT: {
            if (power < 0.25f) {
                mpRumbles[4].Start(pController);
            } else if (power < 0.5f) {
                mpRumbles[5].Start(pController);
            } else if (power < 0.75f) {
                mpRumbles[6].Start(pController);
            } else {
                mpRumbles[7].Start(pController);
            }
            break;
        }
        }
    }

    BOOL tee = RPGolBallManager::GetInstance()->GetCurrentBall()->IsOnTee();
    RPGolVec3 pos(RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos());
    const RPGolVec2& rShotDir =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mShotDir;
    RPGolVec3 dir(rShotDir.x, 0.0f, rShotDir.y);

    if (!noSwing && !noEffect && tee &&
        spInstance->GetClubType() != EClub_PT) {
        RPGolEffect effect("Gol_tee_shot", pos, dir);
        effect.setPowerSpecDir(LerpClamp(power, 0.35f, 0.7f));
        effect.setLife(LerpClamp(power, 20.0f, 47.0f));
    }

    mpSound->fn_802B7888(attr, power);

    if (!tee && !noSwing && !noEffect) {
        power = RPGolUtlInline::Clamp(power, 0.0f, 1.0f);
        f32 radius = RPGolBall::fn_8029792C();

        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, pos);
        RPGolVec3 ground;
        RPGolVec3 normal;
        RPGolKColManager::GetInstance()->FindGround(xz, &ground, &normal, NULL,
                    NULL);

        RPGolPose pose;
        RPGolUtlMtx::FromUpDir(&pose.dir, normal, dir);
        pose.pos = ground;
        pose.pos.AddScaled(normal, -radius);

        switch (attr) {
        case 1: {
            if (type == EClub_PT) {
                break;
            }
            RPGolEffect effect("Gol_fairway_shot", pose);
            effect.setLife(Lerp(power, 30.0f, 45.0f));
            effect.setEmitRatio(Lerp(power, 5.0f, 20.0f));
            effect.setPowerSpecDir(Lerp(power, 0.3f, 0.5f));
            effect.setPowerRadiationDir(Lerp(power, 0.3f, 0.6f));
            break;
        }
        case 2: {
            if (type == EClub_PT) {
                break;
            }
            if (type != EClub_WD) {
                mpHoleEffect->create();
                mpHoleEffect->setMtx(pose.ToMtx());
                mpHoleEffect->update();
                RPGolEffect straw("Gol_rough_shot_waraji", pose);
                RPGolEffect soil("Gol_rough_shot_soil", pose);
            }
            RPGolEffect effect("Gol_rough_shot_leaf", pose);
            break;
        }
        case 3: {
            if (type == EClub_PT) {
                break;
            }
            if (type == EClub_WD) {
                power = 0.5f;
            }
            RPGolEffect effect1("Gol_bunker_shot01", pose);
            effect1.setLife(Lerp(power, 30.0f, 45.0f));
            effect1.setEmitRatio(Lerp(power, 1.0f, 13.0f));
            effect1.setPowerSpecDir(Lerp(power, 0.4f, 1.3f));
            effect1.setPowerRadiationDir(Lerp(power, 0.0f, 0.5f));
            RPGolEffect effect2("Gol_bunker_shot02", pose);
            effect2.setLife(Lerp(power, 30.0f, 45.0f));
            effect2.setEmitRatio(Lerp(power, 30.0f, 80.0f));
            effect2.setPowerSpecDir(Lerp(power, 0.5f, 1.3f));
            effect2.setPowerRadiationDir(Lerp(power, 0.3f, 0.5f));
            break;
        }
        }
    }
}

void RPGolClubManager::ResetSearch() {
    for (int i = 0; i < POWER_NUM; i++) {
        mDistances[i] = -9999.0f;
        mpErrors = &mErrors[PADDING_NUM];
        mSmoothed[i] = -9999.0f;
    }
    for (int i = 0; i < POWER_NUM + PADDING_NUM * 2; i++) {
        mErrors[i] = 9999.0f;
    }

    mProgress = INDEX_NONE;
    mMinError = 9999.0f;
    mBestIndex = 0;
}

inline void RPGolClubManager::StartSearch() {
    RPGolVec3 vel;
    f32 spin;
    f32 power = IndexToPower(mOrder[mProgress]);
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    GetClub()->Shoot(power, pPlayer->mShotDir,
                     pPlayer->mGroundAttr, &vel, &spin);
    mpSimBall->CopyPrediction(RPGolBallManager::GetInstance()->GetCurrentBall(),
                              NULL);
    mpSimBall->ShootDirect(vel, spin, 0.0f);
}

/**
 * @brief Maps a value from one range to another, without a limit
 *
 * NOTE: Same result as RPGolUtlInline::Map. Only this order of the
 * assignments gives the constants and the loads of the original.
 */
static inline f32 MapRange(f32 x, f32 inMin, f32 inMax, f32 outMin,
                           f32 outMax) {
    f32 range = inMax;
    f32 value = outMin;
    range -= inMin;
    f32 zero = 0.0f;
    if (range == zero) {
        value = outMin;
    } else {
        value = outMin + (outMax - outMin) * (x - inMin) / range;
    }
    return value;
}

static inline BOOL UpdateMin(f32* pMin, f32 value) {
    if (value < *pMin) {
        *pMin = value;
        return TRUE;
    }
    return FALSE;
}

// NOTE: Nonmatching. Two registers are swapped in the loop over the errors: the
// original keeps the pointer to the errors in r26 and the length in r27. About
// 60 forms were tried (scope and order of the variables, no length variable,
// shared loop counters, a pointer or a copy of the error, other splits of
// GetRangeIndex).
void RPGolClubManager::CalcSearch() {
    int len;
    if (mProgress == INDEX_NONE) {
        mProgress = 0;
        StartSearch();
    }

    if (mProgress <= POWER_MAX) {
        for (int i = 0; i < 160; i++) {
            if (StepSearch()) {
                mProgress++;
                if (mProgress > POWER_MAX) {
                    break;
                }
                StartSearch();
            }
        }
    }

    for (int i = 1; i <= PADDING_NUM; i++) {
        mpErrors[-i] = mpErrors[0];
        mpErrors[POWER_MAX + i] = mpErrors[POWER_MAX];
    }

    mMinError = 9999.0f;
    mBestIndex = 0;

    BOOL inside = FALSE;
    int start = 0;
    int best = 0;
    int bestLen = 0;
    for (int i = 0; i < POWER_NUM; i++) {
        if (mErrors[i + PADDING_NUM] == 0.0f) {
            mSmoothed[i] = 0.0f;
            if (!inside) {
                start = i;
                inside = TRUE;
            }
        } else {
            mSmoothed[i] =
                (mErrors[i] + 5.0f * mErrors[i + 1] + 15.0f * mErrors[i + 2] +
                 30.0f * mErrors[i + 3] + 45.0f * mErrors[i + 4] +
                 51.0f * mErrors[i + 5] + 45.0f * mErrors[i + 6] +
                 30.0f * mErrors[i + 7] + 15.0f * mErrors[i + 8] +
                 5.0f * mErrors[i + 9] + mErrors[i + 10]) /
                243.0f;
            if (inside) {
                inside = FALSE;
                len = i - start;
                if (len > bestLen) {
                    f32 t = GetRangeRate();
                    bestLen = len;
                    best = GetRangeIndex(t, start, i);
                }
            }
        }

        if (UpdateMin(&mMinError, mSmoothed[i])) {
            mBestIndex = i;
        }
    }

    if (inside) {
        len = POWER_MAX - start;
        if (len > bestLen) {
            f32 t = GetRangeRate();
            bestLen = len;
            best = GetRangeIndex(t, start, POWER_MAX);
        }
    }

    if (bestLen > 0) {
        mBestIndex = best;
    }
}

static inline f32 GetMaxDistance() {
    return 9.144f * RPGolClubManager::GetInstance()->GetClub()->GetMaxDistance();
}

BOOL RPGolClubManager::StepSearch() {
    BOOL stopped = FALSE;
    BOOL penalty = FALSE;
    RPGolVec3 pos;
    u16 attr;

    if (mpSimBall->mIsMoving) {
        mpSimBall->Step(FALSE);

        if (mpSimBall->mState != RPGolBall::EState_Normal) {
            mpSimBall->Stop();
            stopped = TRUE;
            penalty = TRUE;

            if (mpSimBall->mState == RPGolBall::EState_Water) {
                if (!mpSimBall->fn_802974B0(&pos, NULL)) {
                    pos = RPGolPlayerManager::GetInstance()
                              ->GetCurrentPlayer()
                              ->mBallPos;
                    attr = RPGolPlayerManager::GetInstance()
                               ->GetCurrentPlayer()
                               ->mGroundAttr;
                }
                goto done;
            }
            if (mpSimBall->mState == RPGolBall::EState_OB ||
                mpSimBall->mState == RPGolBall::EState_3) {
                pos = RPGolPlayerManager::GetInstance()
                          ->GetCurrentPlayer()
                          ->mBallPos;
                attr = RPGolPlayerManager::GetInstance()
                           ->GetCurrentPlayer()
                           ->mGroundAttr;
                goto done;
            }
        }
        if (!mpSimBall->mIsMoving) {
            stopped = TRUE;
            pos = mpSimBall->GetPos();
            attr = mpSimBall->mAttr;
        }
    }

done:
    if (stopped) {
        int index = mOrder[mProgress];
        BOOL hitPin = mpSimBall->IsHitPin();

        f32 error;
        if (!hitPin && mpSimBall->IsInCup()) {
            error = 0.0f;
        } else {
            const RPGolVec3& rCup =
                RPGolFieldManager::GetInstance()->GetPinPos();
            RPGolVec2 diff(pos.x - rCup.x, pos.z - rCup.z);
            error = nw4r::math::FSqrt(diff.LenSq());
            if (attr == 2) {
                error *= 1.1f;
            }
            if (attr == 3) {
                error *= 1.3f;
            }
            if (penalty) {
                error *= 2.0f;
            }
            if (hitPin) {
                error += 0.1f * GetMaxDistance();
            }
        }

        mDistances[index] = error;
        mpErrors[index] = error;

        // Fill the powers up to the closest known ones
        int prev = mPrev[index];
        if (prev != INDEX_NONE) {
            int num = index - prev;
            f32 value = mDistances[prev];
            f32 step = (error - value) / num;
            for (int i = 1; i < num; i++) {
                value += step;
                mpErrors[prev + i] = value;
            }
        }

        int next = mNext[index];
        if (next != INDEX_NONE) {
            int num = next - index;
            f32 value = mDistances[next];
            f32 step = (value - error) / num;
            for (int i = 1; i < num; i++) {
                value -= step;
                mpErrors[next - i] = value;
            }
        }
    }

    return stopped;
}

void RPGolClubManager::InitOrder() {
    int num = 0;
    mOrder[0] = 0;
    for (int step = POWER_MAX; step > 0; step >>= 1) {
        mOrder[++num] = step;
        int i = step;
        while (TRUE) {
            i += step * 2;
            if (i >= POWER_NUM) {
                break;
            }
            mOrder[++num] = i;
        }
    }

    mPrev[0] = INDEX_NONE;
    mNext[0] = INDEX_NONE;
    mPrev[POWER_MAX] = 0;
    mNext[POWER_MAX] = INDEX_NONE;

    for (int i = 2; i < POWER_NUM; i++) {
        int value = mOrder[i];
        int prev = 0;
        int next = POWER_MAX;
        for (int j = 0; j < i; j++) {
            int other = mOrder[j];
            if (prev < other && other < value) {
                prev = other;
            }
            if (value < other && other < next) {
                next = other;
            }
        }
        mPrev[value] = prev == value - 1 ? INDEX_NONE : prev;
        mNext[value] = next == value + 1 ? INDEX_NONE : next;
    }
}

f32 RPGolClubManager::ToShotPower(f32 power, u16 attr) {
    return RPGolUtlInline::Clamp(GetClub()->ToShotPower(power, attr), 0.0f,
                                 RPGolGlobal::MAX_POWER);
}

static inline f32 MapBiasClamp(f32 bias, f32 x, f32 inMax, f32 outMin,
                               f32 outMax) {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::MapBias(bias, x, 0.0f, inMax, outMin, outMax), outMin,
        outMax);
}

static inline f32 Abs(f32 x) {
    x = x > 0.0f ? x : -x;
    return x;
}

static inline BOOL IsCloser(f32 a, f32 b) {
    return a * a < b * b;
}

/**
 * @brief Gets how much of the difference to the best power stays
 */
static inline f32 GetAssistRate(f32 diff, BOOL inCup) {
    f32 rate = MapBiasClamp(0.001f, diff, 0.3f, 0.5f, 1.0f);
    if (inCup) {
        f32 cupRate = MapBiasClamp(0.05f, diff, 0.05f, 0.01f, 1.0f);
        if (IsCloser(cupRate, rate)) {
            rate = cupRate;
        }
    }
    return rate;
}

f32 RPGolClubManager::AssistPower(f32 power, u16 attr) {
    RPGolClub* pClub = GetClub();
    f32 shot = pClub->ToShotPower(power, attr);
    f32 result = shot;

    if (power < 1.0f && mMinError < 300.0f) {
        f32 bestShot = mBestIndex / 256.0f;
        f32 best = pClub->ToSwingPower(bestShot, attr);
        f32 diff = Abs(power - best);
        BOOL inCup = mMinError == 0.0f;

        f32 rate;
        if (mClub == EClub_PT) {
            if (inCup) {
                f32 dist = fn_8029E6D8(
                    RPGolPlayerManager::GetInstance()->GetCurrentPlayer());
                f32 far = RPGolUtlInline::Clamp(
                    RPGolUtlInline::Map(dist, 5.0f, 150.0f, 0.0f, 1.0f), 0.0f,
                    1.0f);
                f32 mid = RPGolUtlInline::Clamp(
                    RPGolUtlInline::Map(dist, 20.0f, 75.0f, 0.0f, 1.0f), 0.0f,
                    1.0f);
                f32 min = power > best ? 0.01f : Lerp(mid, 1.0f, 0.01f);
                f32 near = MapBiasClamp(0.05f, diff, 0.2f, min, 1.0f);
                rate = Lerp(far, near, GetAssistRate(diff, inCup));
            } else {
                rate = GetAssistRate(diff, FALSE);
            }
        } else {
            rate = GetAssistRate(diff, inCup);
        }

        result = Lerp(rate, bestShot, shot);
    }

    return RPGolUtlInline::Clamp(result, 0.0f, RPGolGlobal::MAX_POWER);
}

f32 RPGolClubManager::GetBestSwingPower(u16 attr) {
    return GetClub()->ToSwingPower(IndexToPower(mBestIndex), attr);
}

f32 RPGolClubManager::GetPowerLimit() {
    return spInstance->GetClub()->GetPowerLimit();
}

void RPGolClubManager::StartOverRumble() {
    RPGolPlayerManager::GetInstance()
        ->GetCurrentPlayer()
        ->GetController()
        ->stopRumbleMgr();
    mpRumbles[8].Start(RPGolPlayerManager::GetInstance()
                           ->GetCurrentPlayer()
                           ->GetController());
}

// NOTE: The original has these two functions here, but the linker removed them,
// because their only calls are inlined. The split in two is a guess.
int RPGolClubManager::GetRangeIndex(f32 t, f32 start, f32 end) {
    int index = Lerp(t, start, end);
    f32 result = 0.5f * (start + end);
    if (index - 12.8f > result) {
        result = index - 12.8f;
    }
    return result;
}

f32 RPGolClubManager::GetRangeRate() {
    f32 dist =
        fn_8029E760(RPGolPlayerManager::GetInstance()->GetCurrentPlayer());
    return RPGolUtlInline::Clamp(MapRange(dist, 15.0f, 10.0f, 0.5f, 1.0f), 0.5f,
                                 1.0f);
}
