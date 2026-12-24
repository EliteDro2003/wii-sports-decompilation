#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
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
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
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

//! Length of a yard in units of the course (ten per meter)
#define YARD 9.144f

/**
 * @brief Parent of the rumble patterns in the debug menu
 */
class RPGolClubRumbleParent : public RPGolDebugObject {
public:
    RPGolClubRumbleParent() {}
    virtual ~RPGolClubRumbleParent() {} // at 0x8
};

static const char* sLeftModels[RPGolClubManager::EClub_Max] = {
    "glf_club_WD_L", "glf_club_IR_L", "glf_club_SW_L", "glf_club_PT_L"};
static const char* sRightModels[RPGolClubManager::EClub_Max] = {
    "glf_club_WD", "glf_club_IR", "glf_club_SW", "glf_club_PT"};

static const char* sLeftResource = "G3D/glf_culb_L.brres";
static const char* sRightResource = "G3D/glf_club.brres";

// MATCH: Not used, but the original data has the strings.
static const char* sClubNames[RPGolClubManager::EClub_Max] = {"ＷＤ", "ＩＲ",
                                                              "ＳＷ", "ＰＴ"};

RPGolClubManager* RPGolClubManager::spInstance;

static inline BOOL IsGreenAttr(u16 attr) {
    return attr == RPGolKColManager::EAttribute_Green ||
           attr == RPGolKColManager::EAttribute_CupSide ||
           attr == RPGolKColManager::EAttribute_Cup;
}

/**
 * @brief Tests whether a shot starts with the putter
 */
static inline BOOL IsPuttAttr(u16 attr) {
    return IsGreenAttr(attr) || attr == RPGolKColManager::EAttribute_GreenEdge;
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

/**
 * @brief Updates the icon of the control pad
 * @details The frame depends on the clubs that the player can change to: 0 for
 * none, 1 for both directions, 2 for the previous club only and 3 for the next
 * one only.
 */
inline void RPGolClubManager::UpdateLayout() {
    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    if (mClub == EClub_PT) {
        if (IsGreenAttr(RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->mGroundAttr)) {
            pArg->mPadFrame = 0;
        } else {
            pArg->mPadFrame = 2;
        }
    } else if (mClub == EClub_WD) {
        pArg->mPadFrame = 3;
    } else {
        pArg->mPadFrame = 1;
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

/**
 * @brief Loads the models of the clubs, and makes the rumble patterns
 */
void RPGolClubManager::LoadResource() {
    RPGrpHandle left = RPGolResourceManager::createModel(
        sLeftResource, RPGolResourceManager::EArchive_GameCommon);
    RPGrpHandle right = RPGolResourceManager::createModel(
        sRightResource, RPGolResourceManager::EArchive_GameCommon);

    for (int i = 0; i < EClub_Max; i++) {
        RPGolModel* pLeftModel = mpClubs[i]->GetLeftModel();
        RPGolModel* pRightModel = mpClubs[i]->GetRightModel();
        pLeftModel->Construct(left, sLeftModels[i], 1, 0, 1, 0, 0, 1);
        pRightModel->Construct(right, sRightModels[i], 1, 0, 1, 0, 0, 1);
        pLeftModel->GetModel()->CreateBoundingInfo(1);
        pRightModel->GetModel()->CreateBoundingInfo(1);
    }

    mpRumbles = new RPGolRumble[ERumble_Max];
    RPGolClubRumbleParent* pParent = new RPGolClubRumbleParent();
    mpRumbles[ERumble_WD].Setup("**--****--****------------------", 20,
                                pParent, "WD", 0);
    mpRumbles[ERumble_Fairway].Setup("**--****------------------------", 20,
                                     pParent, "IR/SW (Fairway)", 0);
    mpRumbles[ERumble_Rough].Setup("*****--***----------------------", 20,
                                   pParent, "IR/SW (Rough)", 0);
    mpRumbles[ERumble_Bunker].Setup("*****---****--------------------", 20,
                                    pParent, "IR/SW (Bunker)", 0);
    mpRumbles[ERumble_PT0].Setup("**--***-------------------------", 20,
                                 pParent, "PT ( 0%-25%)", 0);
    mpRumbles[ERumble_PT25].Setup("**--***-------------------------", 20,
                                  pParent, "PT (25%-50%)", 0);
    mpRumbles[ERumble_PT50].Setup("**--****------------------------", 20,
                                  pParent, "PT (50%-75%)", 0);
    mpRumbles[ERumble_PT75].Setup("**--*****-----------------------", 20,
                                  pParent, "PT (75%-100%)", 0);
    mpRumbles[ERumble_Over].Setup("***-------****-------****-------", 45,
                                  pParent, "Over", 0);
}

/**
 * @brief Selects the wood, until SetupShot selects the first club
 */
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

/**
 * @brief Changes to the next or the previous club
 * @details The clubs go from the wood to the putter. There is no change on the
 * green, and none past the ends of the list. An error sound plays instead.
 */
void RPGolClubManager::ChangeClub(BOOL next) {
    if (IsGreenAttr(RPGolPlayerManager::GetInstance()
                        ->GetCurrentPlayer()
                        ->mGroundAttr)) {
        StartSe(START_SE_TR_ClubChangeError_CTSP);
        StartSe(START_SE_TR_ClubChangeError_TVSP);
        return;
    }

    if (next) {
        if (mClub < EClub_PT) {
            mClub++;
            RPGolPlayerManager::GetInstance()->OnChangeClub();
            ResetSearch();
            StartSe(SE_TR_ClubChange_CTSP);
            StartSe(SE_TR_ClubChange_TVSP);
        } else {
            StartSe(START_SE_TR_ClubChangeError_CTSP);
            StartSe(START_SE_TR_ClubChangeError_TVSP);
        }
    } else {
        if (mClub > EClub_WD) {
            mClub--;
            RPGolPlayerManager::GetInstance()->OnChangeClub();
            ResetSearch();
            StartSe(SE_TR_ClubChange_CTSP);
            StartSe(SE_TR_ClubChange_TVSP);
        } else {
            StartSe(START_SE_TR_ClubChangeError_CTSP);
            StartSe(START_SE_TR_ClubChangeError_TVSP);
        }
    }

    UpdateLayout();
}

/**
 * @brief Selects the first club of a shot
 * @details On and next to the green this is the putter. "Hitting the green"
 * uses the sand wedge. In all other cases it is the shortest club that reaches
 * the cup, or else the longest one. The wood is left out in a bunker.
 */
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

        // How far the best club goes past the cup, negative if it is too short
        f32 dist = pPlayer->GetPinDistance();
        f32 best = -dist;
        mClub = EClub_Max;

        for (int i = 0; i < EClub_Max; i++) {
            if (i == EClub_PT) {
                continue;
            }
            if (i == EClub_WD && attr == RPGolKColManager::EAttribute_Bunker) {
                continue;
            }

            f32 reach = YARD * mpClubs[i]->GetMaxDistance();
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

        // The ball lies at the pin
        if (mClub == EClub_Max) {
            mClub = EClub_SW;
        }
    }

    RPGolPlayerManager::GetInstance()->OnChangeClub();
    UpdateLayout();
    mpHoleEffect->forceKill();
}

/**
 * @brief Gets the distance of the current club, in units of the course
 */
f32 RPGolClubManager::GetClubDistance() {
    return YARD * spInstance->GetClub()->GetDistance();
}

/**
 * @brief Gets the model of the current club
 *
 * @param next Whether to get the model of the next club instead
 */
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

/**
 * @brief Starts the sound of the club that swings down
 * @details This is before the club gets to the ball, in practice swings too.
 *
 * @param power Swing power
 * @param attr Ground attribute under the ball
 */
void RPGolClubManager::StartSwingSound(f32 power, u16 attr) {
    f32 volume = GetClub()->GetSwingVolume(power, attr);
    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);

    switch (GetClub()->GetType()) {
    case EClub_WD: {
        mpSound->StartSwing(SE_TR_SWING_DRIVER, volume);
        mpSound->StartSwing(SE_TR_SWING_DRIVER_TVSP, volume);
        break;
    }
    case EClub_IR:
    case EClub_SW: {
        mpSound->StartSwing(SE_TR_SWING_IRON, volume);
        mpSound->StartSwing(SE_TR_SWING_IRON_TVSP, volume);
        break;
    }
    case EClub_PT: {
        mpSound->StartSwing(SE_TR_SWING_PUTTER, volume);
        mpSound->StartSwing(SE_TR_SWING_PUTTER_TVSP, volume);
        break;
    }
    }
}

/**
 * @brief Starts the sounds, the rumble and the effects of a shot
 *
 * @param power Swing power
 * @param attr Ground attribute under the ball
 * @param noSwing Whether to start only the sound of the ground. Practice swings
 * with the putter use this
 * @param noEffect Whether to skip the effects (FALSE in all calls)
 */
void RPGolClubManager::StartShotEffect(f32 power, u16 attr, BOOL noSwing,
                                       BOOL noEffect) {
    int type = GetClub()->GetType();
    power = GetClub()->GetImpactPower(power, attr);
    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);

    // Sound of the club
    if (!noSwing) {
        switch (type) {
        case EClub_WD: {
            mpSound->StartSwing(SE_TR_DRIVER_HIT, power);
            mpSound->StartSwing(SE_TR_DRIVER_HIT_TVSP, power);
            break;
        }
        case EClub_IR:
        case EClub_SW: {
            mpSound->StartSwing(SE_TR_IRON_HIT, power);
            mpSound->StartSwing(SE_TR_IRON_HIT_TVSP, power);
            break;
        }
        case EClub_PT: {
            mpSound->StartSwing(SE_TR_PUTTER_HIT, power);
            mpSound->StartSwing(SE_TR_PUTTER_HIT_TVSP, power);
            break;
        }
        }
    }

    // Rumble
    if (!noSwing) {
        RPGolPlayer* pPlayer =
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
        u16 ground = pPlayer->mGroundAttr;
        EGG::CoreController* pController = pPlayer->GetController();

        switch (type) {
        case EClub_WD: {
            mpRumbles[ERumble_WD].Start(pController);
            break;
        }
        case EClub_IR:
        case EClub_SW: {
            if (ground == RPGolKColManager::EAttribute_Rough) {
                mpRumbles[ERumble_Rough].Start(pController);
            } else if (ground == RPGolKColManager::EAttribute_Bunker) {
                mpRumbles[ERumble_Bunker].Start(pController);
            } else {
                mpRumbles[ERumble_Fairway].Start(pController);
            }
            break;
        }
        case EClub_PT: {
            if (power < 0.25f) {
                mpRumbles[ERumble_PT0].Start(pController);
            } else if (power < 0.5f) {
                mpRumbles[ERumble_PT25].Start(pController);
            } else if (power < 0.75f) {
                mpRumbles[ERumble_PT50].Start(pController);
            } else {
                mpRumbles[ERumble_PT75].Start(pController);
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

    // Effect of a shot from the tee
    if (!noSwing && !noEffect && tee &&
        spInstance->GetClubType() != EClub_PT) {
        RPGolEffect effect("Gol_tee_shot", pos, dir);
        effect.setPowerSpecDir(LerpClamp(power, 0.35f, 0.7f));
        effect.setLife(LerpClamp(power, 20.0f, 47.0f));
    }

    // Sound of the ground
    mpSound->StartShot(attr, power);

    // Grass or sand that flies away, but not with the putter
    if (!tee && !noSwing && !noEffect) {
        power = RPGolUtlInline::Clamp(power, 0.0f, 1.0f);
        f32 radius = RPGolBall::GetRadius();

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
        case RPGolKColManager::EAttribute_Fairway: {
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
        case RPGolKColManager::EAttribute_Rough: {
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
        case RPGolKColManager::EAttribute_Bunker: {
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

/**
 * @brief Starts the search for the best power again
 * @details The club and the direction of the shot change the result.
 */
void RPGolClubManager::ResetSearch() {
    for (int i = 0; i < POWER_NUM; i++) {
        mSimErrors[i] = -9999.0f;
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

/**
 * @brief Shoots the simulated ball with the next power, without side spin
 */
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
 * @brief Lowers a minimum
 *
 * @return Whether the value is a new minimum
 */
static inline BOOL UpdateMin(f32* pMin, f32 value) {
    if (value < *pMin) {
        *pMin = value;
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Chooses a power from a range of powers that end in the cup, if the
 * range is the longest one so far
 *
 * @param start First power
 * @param end Last power, or the one after it
 * @param[in,out] pBest Chosen power
 * @param[in,out] pBestLen Length of the longest range
 */
inline void RPGolClubManager::UpdateRange(int start, int end, int* pBest,
                                          int* pBestLen) {
    int len = end - start;
    if (len > *pBestLen) {
        f32 t = GetRangeRate();
        *pBestLen = len;
        *pBest = GetRangeIndex(t, start, end);
    }
}

/**
 * @brief Searches for the shot power that ends closest to the cup
 * @details The search takes many frames. Each call moves the simulated ball by
 * 160 steps, which are 40 frames of a shot. When the ball stops, the next power
 * starts.
 *
 * Each call then finds the best power from the errors so far. Powers that end
 * in the cup come first: the longest range of them wins.
 */
void RPGolClubManager::CalcSearch() {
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

    // Repeat the first and the last value for the smoothing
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
            // Weights of a mean of three neighbors, applied five times
            mSmoothed[i] =
                (mErrors[i] + 5.0f * mErrors[i + 1] + 15.0f * mErrors[i + 2] +
                 30.0f * mErrors[i + 3] + 45.0f * mErrors[i + 4] +
                 51.0f * mErrors[i + 5] + 45.0f * mErrors[i + 6] +
                 30.0f * mErrors[i + 7] + 15.0f * mErrors[i + 8] +
                 5.0f * mErrors[i + 9] + mErrors[i + 10]) /
                243.0f;
            if (inside) {
                inside = FALSE;
                UpdateRange(start, i, &best, &bestLen);
            }
        }

        if (UpdateMin(&mMinError, mSmoothed[i])) {
            mBestIndex = i;
        }
    }

    if (inside) {
        UpdateRange(start, POWER_MAX, &best, &bestLen);
    }

    if (bestLen > 0) {
        mBestIndex = best;
    }
}

/**
 * @brief Gets the longest distance of the current club, in units of the course
 */
static inline f32 GetMaxDistance() {
    return YARD *
           RPGolClubManager::GetInstance()->GetClub()->GetMaxDistance();
}

/**
 * @brief Moves the simulated ball by one step
 * @details When the ball stops, its distance to the cup becomes the error of
 * the power. For a lost ball, the place of the next shot counts. The error gets
 * larger in the rough, in a bunker, after the ball is lost and when it hit the
 * flag. In the cup it is zero, unless the ball hit the flag.
 *
 * @bug When the ball falls into water and there is a place to drop it, attr
 * gets no value. Its register still holds the loop counter of CalcSearch. So
 * the error gets the factor of the rough in the third step of a call, that of
 * the bunker in the fourth, and none in all others.
 *
 * @return Whether the ball stopped
 */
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
                // The next shot is from the drop place, or from here again
                if (!mpSimBall->FindDropPos(&pos, NULL)) {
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
                mpSimBall->mState == RPGolBall::EState_Valley) {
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
    // Rate the power, and update the table around it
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
            if (attr == RPGolKColManager::EAttribute_Rough) {
                error *= 1.1f;
            }
            if (attr == RPGolKColManager::EAttribute_Bunker) {
                error *= 1.3f;
            }
            if (penalty) {
                error *= 2.0f;
            }
            if (hitPin) {
                error += 0.1f * GetMaxDistance();
            }
        }

        mSimErrors[index] = error;
        mpErrors[index] = error;

        // Interpolate the powers up to the closest known ones
        int prev = mPrev[index];
        if (prev != INDEX_NONE) {
            int num = index - prev;
            f32 value = mSimErrors[prev];
            f32 step = (error - value) / num;
            for (int i = 1; i < num; i++) {
                value += step;
                mpErrors[prev + i] = value;
            }
        }

        int next = mNext[index];
        if (next != INDEX_NONE) {
            int num = next - index;
            f32 value = mSimErrors[next];
            f32 step = (value - error) / num;
            for (int i = 1; i < num; i++) {
                value -= step;
                mpErrors[next - i] = value;
            }
        }
    }

    return stopped;
}

/**
 * @brief Makes the order of the search, from coarse to fine
 * @details First come 0 and 256, then 128, then 64 and 192, and so on. So the
 * search has a rough result early.
 */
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

    // Closest powers on both sides that come earlier in the order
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

/**
 * @brief Converts the swing power to the shot power
 *
 * @param power Swing power
 * @param attr Ground attribute under the ball
 */
f32 RPGolClubManager::ToShotPower(f32 power, u16 attr) {
    return RPGolUtlInline::Clamp(GetClub()->ToShotPower(power, attr), 0.0f,
                                 RPGolGlobal::MAX_POWER);
}

/**
 * @brief Maps a value from the range between 0 and inMax to another range along
 * a bias curve, and limits the result
 */
static inline f32 MapBiasClamp(f32 bias, f32 x, f32 inMax, f32 outMin,
                               f32 outMax) {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::MapBias(bias, outMin, outMax, 0.0f, inMax, x), outMin,
        outMax);
}

static inline f32 Abs(f32 x) {
    x = x > 0.0f ? x : -x;
    return x;
}

/**
 * @brief Tests whether a is closer to zero than b
 */
static inline BOOL IsCloser(f32 a, f32 b) {
    return a * a < b * b;
}

/**
 * @brief Gets how much of the difference to the best power stays
 *
 * @param diff Difference between the swing powers
 * @param inCup Whether the best power ends in the cup. The help is then much
 * stronger for a small difference
 * @return 0.01 to 1. 1 is no help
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

/**
 * @brief Converts the swing power to the shot power, and moves it toward the
 * best power
 * @details There is no help for a full swing, or when the smallest error is 300
 * or more (30 meters). The help gets weaker with a larger difference between
 * the swing and the best power.
 *
 * @param power Swing power
 * @param attr Ground attribute under the ball
 */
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
                f32 dist = RPGolPlayerManager::GetInstance()
                               ->GetCurrentPlayer()
                               ->GetPinDistanceXZ();
                // 0 up to half a meter, 1 from 15 meters
                f32 far = RPGolUtlInline::Clamp(
                    RPGolUtlInline::Map(0.0f, 1.0f, 5.0f, 150.0f, dist), 0.0f,
                    1.0f);
                // 0 up to two meters, 1 from 7.5 meters
                f32 mid = RPGolUtlInline::Clamp(
                    RPGolUtlInline::Map(0.0f, 1.0f, 20.0f, 75.0f, dist), 0.0f,
                    1.0f);
                // A short putt that is too weak gets almost no help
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

/**
 * @brief Gets the swing power that ends closest to the cup
 *
 * @param attr Ground attribute under the ball
 */
f32 RPGolClubManager::GetBestSwingPower(u16 attr) {
    return GetClub()->ToSwingPower(IndexToPower(mBestIndex), attr);
}

/**
 * @brief Gets the power limit of the current club on the current ground
 */
f32 RPGolClubManager::GetPowerLimit() {
    return spInstance->GetClub()->GetPowerLimit();
}

/**
 * @brief Starts the rumble of a swing with too much power
 */
void RPGolClubManager::StartOverRumble() {
    RPGolPlayerManager::GetInstance()
        ->GetCurrentPlayer()
        ->GetController()
        ->stopRumbleMgr();
    mpRumbles[ERumble_Over].Start(RPGolPlayerManager::GetInstance()
                                      ->GetCurrentPlayer()
                                      ->GetController());
}

// MATCH: The two functions below are only inlined. Their place in the file
// decides the order of the constants.

/**
 * @brief Chooses a power inside a range of powers that end in the cup
 * @details The result is a twentieth of a full shot below the power at t, but
 * not below the middle of the range.
 *
 * @param t Position in the range (0 to 1)
 * @param start First power
 * @param end Last power
 */
int RPGolClubManager::GetRangeIndex(f32 t, f32 start, f32 end) {
    int index = Lerp(t, start, end);
    f32 result = 0.5f * (start + end);
    if (index - 12.8f > result) {
        result = index - 12.8f;
    }
    return result;
}

/**
 * @brief Gets the position in the range of powers that end in the cup
 * @details The middle when the cup is 1.5 meters away or more, and the highest
 * power within one meter.
 */
f32 RPGolClubManager::GetRangeRate() {
    f32 dist =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetPinDistance();
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(0.5f, 1.0f, 15.0f, 10.0f, dist), 0.5f, 1.0f);
}
