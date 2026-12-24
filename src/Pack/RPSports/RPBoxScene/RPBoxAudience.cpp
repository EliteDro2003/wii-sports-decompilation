#include <Pack/RPSports/RPBoxScene/RPBoxAudience.h>

#include <Pack/RPGraphics/RPGrpCaptureTexture.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpTexture.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <egg/gfxe.h>

#include <nw4r/math.h>

// NOTE: The names of the tables are guesses.

//! Number of icons of each size
static const u16 ICON_NUMS[] = {16, 64};
//! Icons in a row of the texture
static const u16 COLUMN_NUMS[] = {8, 16};
//! Rows of icons in the texture
static const u16 ROW_NUMS[] = {2, 4};
//! Distance of the first row from the top of the texture
static const u16 ROW_OFFSETS[] = {0, 128};

static const char* sModelNames[] = {"box_avatarC", "box_avatarB",
                                    "box_avatarA"};
static const char* sAnmNames[] = {"box_avatarA", "box_avatarB", "box_avatarC"};

//! Fall of the excitement per frame
static const f32 LEVEL_FALL = 0.001f;
//! Excitement of EAnm_Excited
static const f32 EXCITED_LEVEL = 0.3f;
//! Excitement of EAnm_Wild
static const f32 WILD_LEVEL = 0.8f;
//! Frames between two cheers
static const u16 CHEER_WAIT = 120;
//! Size of the back of the head in the corner of an icon, in pixels
static const u16 BACK_ICON_SIZE = 8;

/**
 * @brief Values of RPBoxDirector::Actions::hitStrength, as in RPBoxCtrl
 */
enum {
    EHitStrength_Light = 1,
    EHitStrength_Middle,
    EHitStrength_Hard,
    EHitStrength_Counter,
};

/**
 * @brief Limits a value to the range from 0 to 1
 */
static inline f32 Clamp(f32 x) {
    if (x < 0.0f) {
        x = 0.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    return x;
}

/**
 * @brief Draws the texture of the spectators and captures it
 * @details Each icon also gets the back of its head in the lower left corner
 * and its favorite color in the lower right corner.
 */
void RPBoxAudience::UserDrawDemo() {
    if (RPGrpRenderer::GetCurrentViewID() == RPBoxScene::EView_Audience &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW) {
        RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();

        for (int i = 0; i < EGroup_Max; i++) {
            Icon* pIcons = i == EGroup_Large ? mLargeIcons : mSmallIcons;
            f32 size = mIconSizes[i];

            for (int row = 0; row < ROW_NUMS[i]; row++) {
                f32 y = pScreen->GetHeight() / 2.0f - ROW_OFFSETS[i] -
                       size * row - size;

                for (int column = 0; column < COLUMN_NUMS[i]; column++) {
                    f32 x = -pScreen->GetWidth() / 2.0f + size * column;

                    nw4r::math::MTX34 mtx;
                    PSMTXScale(mtx, size, size, 1.0f);
                    PSMTXTransApply(mtx, mtx, x, y, 0.0f);

                    int icon = row * COLUMN_NUMS[i] + column;
                    RPGrpTexture front(pIcons[icon].pFront->GetResTIMG());
                    RPGrpTexture back(pIcons[icon].pBack->GetResTIMG());

                    // Face
                    GXLoadTexObj(&front.GetTexObj(), GX_TEXMAP0);
                    EGG::StateGX::GXSetAlphaUpdate_(true);
                    EGG::DrawGX::BeginDrawScreen(false, true, false);
                    EGG::DrawGX::SetBlendMode(EGG::DrawGX::BLEND_NONE);
                    EGG::DrawGX::DrawDL(EGG::DrawGX::DL_SCREEN_TEXTURE, mtx,
                                        EGG::DrawGX::WHITE);
                    EGG::StateGX::GXSetAlphaUpdate_(false);

                    // Back of the head
                    f32 backSize = 8.0f;
                    PSMTXScale(mtx, backSize, backSize, 1.0f);
                    PSMTXTransApply(mtx, mtx, x, y, 0.0f);
                    GXColor backColor = {255, 255, 255, 255};
                    GXLoadTexObj(&back.GetTexObj(), GX_TEXMAP0);
                    EGG::DrawGX::DrawDL(EGG::DrawGX::DL_SCREEN_TEXTURE, mtx,
                                        backColor);

                    // Favorite color
                    f32 colorSize = 4.0f;
                    PSMTXScale(mtx, colorSize, colorSize, 1.0f);
                    PSMTXTransApply(mtx, mtx, x + size - colorSize, y, 0.0f);
                    GXColor favorite = pIcons[icon].pFront->GetFavoriteColor();
                    favorite.a = 255;
                    EGG::DrawGX::BeginDrawScreen(false, false, false);
                    EGG::DrawGX::DrawDL(EGG::DrawGX::DL_SCREEN, mtx, favorite);
                }
            }
        }

        mpTexture->Capture();
    }
}

/**
 * @brief Hides the spectators in the picture of the big screen
 */
void RPBoxAudience::UserDraw() {
    if (IsActive() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
        mpModels[mModel]->SetVisible(RPGrpRenderer::GetCurrentViewID() !=
                                     RPBoxScene::EView_HallScreen);
    }
}

/**
 * @brief Does nothing at the end of the scene
 */
void RPBoxAudience::VF_0x24() {}

/**
 * @brief Updates the excitement, the animation and the sound
 * @bug The arguments of StartBlend are the wrong way around. The length of a
 * blend is the current frame of the animation (mFrame), and not 8. At frame 0
 * there is no blend.
 * @note The audience never boos, see RPBoxDirector::CalcActions.
 */
void RPBoxAudience::VF_0x20() {
    // Calm down
    mSoundLevel -= LEVEL_FALL;
    mAnmLevel -= LEVEL_FALL;
    mAnmBurst *= 0.9f;
    if (mSoundLevel < 0.0f) {
        mSoundLevel = 0.0f;
    }
    if (mAnmLevel < 0.0f) {
        mAnmLevel = 0.0f;
    }
    if (mAnmBurst < 0.0f) {
        mAnmBurst = 0.0f;
    }

    if (mVoiceTimer != 0) {
        mVoiceTimer--;
    }

    // Hits
    if (RPBoxScene::GetInstance()->GetDirector()->mActions.hit != 0 &&
        (RPBoxScene::GetInstance()->GetDirector()->mStatus &
         RPBoxDirector::EStatus_Fight)) {
        u8 strength =
            RPBoxScene::GetInstance()->GetDirector()->mActions.hitStrength;

        if (mVoiceTimer == 0) {
            if (strength == EHitStrength_Middle) {
                RPBoxScene::GetInstance()->GetSound()->PlayCheer(
                    RPBoxSound::ECheer_HitMid);
                mVoiceTimer = CHEER_WAIT;
            } else if (strength == EHitStrength_Hard ||
                       strength == EHitStrength_Counter) {
                RPBoxScene::GetInstance()->GetSound()->PlayCheer(
                    RPBoxSound::ECheer_Hit);
                mVoiceTimer = CHEER_WAIT;
            }
        }

        if (strength == EHitStrength_Light) {
            mSoundLevel += 0.04f;
            mAnmLevel += 0.04f;
            mAnmBurst += 0.32f;
        } else if (strength == EHitStrength_Middle) {
            mSoundLevel += 0.05f;
            mAnmLevel += 0.05f;
            mAnmBurst += 0.4f;
        } else if (strength == EHitStrength_Hard) {
            mSoundLevel += 0.1f;
            mAnmLevel += 0.1f;
            mAnmBurst += 0.8f;
        } else if (strength == EHitStrength_Counter) {
            mSoundLevel += 0.2f;
            mAnmLevel += 0.2f;
            mAnmBurst += 1.6f;
        }
    }

    // Knockdowns and blocks. The bonus is always 0
    f32 bonus = 0.0f;
    if (RPBoxScene::GetInstance()->GetDirector()->mActions.down != 0) {
        mSoundLevel = 1.0f;
        mAnmLevel = 1.0f;
    }
    if (RPBoxScene::GetInstance()->GetDirector()->mActions.block != 0) {
        mSoundLevel += 0.02f;
        mAnmLevel += 0.02f;
    }

    // Without a punch for 600 frames, boo after 500 to 1000 more
    if (static_cast<u32>(RPBoxScene::GetInstance()
                             ->GetDirector()
                             ->mActions.noPunchFrame) >= 600) {
        if (mBooTimer == -1) {
            f32 random = 500.0f * RPUtlRandom::getF32();
            mBooTimer = 500.0f + random;
        }

        mBooTimer--;
        if (mBooTimer == 0) {
            RPBoxScene::GetInstance()->GetSound()->PlayCheer(
                RPBoxSound::ECheer_Boo);
            mBooTimer = -1;
        }
    } else {
        mBooTimer = -1;
    }

    // Volume and excitement. Both rise at once and fall slowly. Later rounds
    // and knockdowns make the audience louder
    f32 target =
        Clamp(mSoundLevel + bonus +
              0.1f * RPBoxScene::GetInstance()->GetMain()->mRound +
              0.05f * RPBoxScene::GetInstance()
                          ->GetDirector()
                          ->mActions.downNum);
    if (mVolume >= target) {
        mVolume = RPBoxLerp(0.05f, mVolume, target);
    } else {
        mVolume = target;
    }

    target = Clamp(bonus + (mAnmLevel + mAnmBurst) +
                   0.1f * RPBoxScene::GetInstance()->GetMain()->mRound +
                   0.05f * RPBoxScene::GetInstance()
                               ->GetDirector()
                               ->mActions.downNum);
    if (mExcitement >= target) {
        mExcitement = RPBoxLerp(0.05f, mExcitement, target);
    } else {
        mExcitement = target;
    }

    if (RPBoxScene::GetInstance()->GetMain()->mState.GetState() ==
        RPBoxMain::EMatchState_Result) {
        mVolume = mExcitement = 1.0f;
    }
    if (RPBoxScene::GetInstance()->GetCameraChanger()->GetState() ==
        RPBoxCameraChanger::EState_ResultScreen) {
        mExcitement = mVolume = 1.0f;
    }

    // Choose the animation
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    switch (mStateMgr.GetState()) {
    case EAnm_Calm:
        if (mExcitement >= EXCITED_LEVEL) {
            mStateMgr.ChangeState(EAnm_Excited);
        }
        break;
    case EAnm_Excited:
        if (mExcitement >= WILD_LEVEL) {
            mStateMgr.ChangeState(EAnm_Wild);
        } else if (mExcitement < EXCITED_LEVEL) {
            mStateMgr.ChangeState(EAnm_Calm);
        }
        break;
    case EAnm_Wild:
        if (mExcitement < WILD_LEVEL) {
            mStateMgr.ChangeState(EAnm_Excited);
        }
        break;
    }

    // Blend to it, once the state has lasted for the length of a blend
    u16 blend = 8;
    if (mStateMgr.GetFrame() >= blend && mAnm != mStateMgr.GetState()) {
        // The length of the blend should come before the start frame. The start
        // frame does not matter, because SetFrame follows
        mpModels[mModel]->GetModelAnm()->StartBlend(
            RPGrpModelAnm::Anm_Chr, mStateMgr.GetState(), mFrame, blend);
        mAnm = mStateMgr.GetState();
    }

    // All animations run at the same frame
    mFrame += RPBoxScene::GetInstance()->GetFrameStep();
    if (mFrame >= mpModels[mModel]->GetModelAnm()->GetNumFrame(
                      RPGrpModelAnm::Anm_Chr, EAnm_Calm)) {
        mFrame = 0.0f;
    }

    mpModels[mModel]->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr,
                                              EAnm_Calm, mFrame);
    mpModels[mModel]->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr,
                                              EAnm_Excited, mFrame);
    mpModels[mModel]->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr,
                                              EAnm_Wild, mFrame);
    mpModels[mModel]->UpdateFrame();
    mpModels[mModel]->Calc();
    RP_DEBUG_STUB_7::AddModel(mpModels[mModel]);

    RPBoxScene::GetInstance()->GetSound()->HoldCheer(mModel, mVolume);
}

/**
 * @brief Does nothing, the spectators have no forces
 */
void RPBoxAudience::VF_0x1C() {}

/**
 * @brief Clears the timers of the voices when the fight starts
 */
void RPBoxAudience::VF_0x18() {
    if (RPBoxScene::GetInstance()->GetDirector()->mStatus &
        RPBoxDirector::EStatus_FightStart) {
        mBooTimer = -1;
        mVoiceTimer = 0;
    }
}

/**
 * @brief Chooses the size of the audience and starts over
 * @details It depends on the skill level of the player. With two players it is
 * always the largest one.
 */
void RPBoxAudience::VF_0x14() {
    mModel = EModel_Small;

    if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Single ||
        RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Demo) {
        f32 level = RPBoxScene::GetInstance()
                        ->GetObjManager()
                        ->GetMiiManager()
                        ->GetSkillLevel(0);
        if (level < 400.0f) {
            mModel = EModel_Small;
        } else if (level < 900.0f) {
            mModel = EModel_Medium;
        } else {
            mModel = EModel_Large;
        }
    } else if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
               RPBoxMain::EMode_Versus) {
        mModel = EModel_Large;
    }

    // Another animation than the state, so that VF_0x20 starts the right one
    mStateMgr.Reset(EAnm_Calm);
    mAnm = EAnm_Wild;
    mSoundLevel = mVolume = 0.0f;
    mAnmLevel = mAnmBurst = mExcitement = 0.0f;
    mFrame = 0.0f;
    mpModels[mModel]->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, EAnm_Calm);
}

/**
 * @brief Loads the models, the animations and the icons
 */
void RPBoxAudience::VF_0x10() {
    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBoxScene::GetStageFile2("G3D/box_avatar.brres"), 0);

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = RPGrpModel::Construct(handle, sModelNames[i], 3, 0, 0);
        mpModels[i]->SetPriorityOpa(2);
        mpModels[i]->ReplaceTexture("box_avatar_dummy",
                                    RPGrpTexture(mpTexture), true);

        mpModels[i]->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr,
                                                 EAnm_Max);
        for (int j = 0; j < EAnm_Max; j++) {
            mpModels[i]->GetModelAnm()->RegistFromResFile(
                RPGrpModelAnm::Anm_Chr, static_cast<u8>(j), handle,
                sAnmNames[j]);
        }
    }

    for (int i = 0; i < EGroup_Max; i++) {
        Icon* pIcons = i == EGroup_Large ? mLargeIcons : mSmallIcons;

        for (int j = 0; j < ICON_NUMS[i]; j++) {
            pIcons[j].pFront->LoadResource();
            pIcons[j].pBack->LoadResource();
        }
    }
}

/**
 * @brief Creates the Miis, their icons and the texture
 */
void RPBoxAudience::VF_0xC() {
    RPSysMiddleDBGenInfo dbInfo;
    dbInfo.SetType(RFLMiddleDBType_HiddenNewer);
    dbInfo.SetNum(MII_MAX);
    mpMiddleDB = new RPSysMiddleDB(&dbInfo);

    RPSysKokeshiLocation location;
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(mpMiddleDB);

    mIconSizes[EGroup_Large] =
        RPBoxScene::GetInstance()
            ->GetScreen(RPBoxScene::EView_Audience)
            ->GetWidth() /
        8;
    mIconSizes[EGroup_Small] =
        RPBoxScene::GetInstance()
            ->GetScreen(RPBoxScene::EView_Audience)
            ->GetWidth() /
        16;

    mpTexture = new RPGrpCaptureTexture(
        RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_Audience),
        GX_TF_RGB5A3);
    mpTexture->GetCapTexture()->setWrapS(GX_REPEAT);
    mpTexture->GetCapTexture()->setWrapT(GX_REPEAT);

    RPSysKokeshiGenInfo info;
    info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
    info.SetLocation(location);

    // The next Mii of the database for each icon (players are skipped), and the
    // same Mii again from the back
    for (int i = 0; i < EGroup_Max; i++) {
        Icon* pIcons = i == EGroup_Large ? mLargeIcons : mSmallIcons;

        info.SetWidth(mIconSizes[i]);
        info.SetHeight(mIconSizes[i]);
        info.SetOverSampling(true);
        info.SetIconBGType(RFLIconBG_Direct);
        GXColor bgColor = {128, 128, 128, 0};
        info.SetIconBGColor(bgColor);

        for (int j = 0; j < ICON_NUMS[i]; j++) {
            pIcons[j].pFront = new RPSysKokeshiIcon(&info);

            RPSysKokeshiGenInfo backInfo = pIcons[j].pFront->GetGenInfo();
            backInfo.SetGenType(RPSysKokeshiManager::cGenType_Direct);
            backInfo.SetWidth(BACK_ICON_SIZE);
            backInfo.SetHeight(BACK_ICON_SIZE);
            backInfo.SetOverSampling(true);
            backInfo.SetIconBGType(RFLIconBG_Direct);
            GXColor backColor = {128, 128, 128, 0};
            backInfo.SetIconBGColor(backColor);
            backInfo.SetIconView(RPSysKokeshiManager::cIconView_Back);
            pIcons[j].pBack = new RPSysKokeshiIcon(&backInfo);
        }
    }
}

RPBoxAudience::~RPBoxAudience() {}

RPBoxAudience::RPBoxAudience() {}
