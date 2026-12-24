#include <Pack/RPSports/RPBoxScene/RPBoxEffect.h>

#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysEffectCreator.h>
#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLifeRing.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRigid.h>

#include <egg/gfxe.h>

#include <nw4r/math.h>

// NOTE: The names of the tables are guesses.

//! Scales of the effects of a hit, by EHit
static const f32 HIT_SCALES[] = {2.0f, 2.0f, 1.8f, 2.0f,
                                 1.0f, 2.0f, 2.0f, 1.0f};

const u32 RPBoxEffect::TAIL_START_FLAGS[SIDE_MAX][TAIL_MAX] = {
    {1 << 2, 1 << 3}, {1 << 4, 1 << 5}};
const u32 RPBoxEffect::TAIL_FLAGS[SIDE_MAX][TAIL_MAX] = {{1 << 6, 1 << 7},
                                                         {1 << 8, 1 << 9}};

//! Sounds of a moving arm for RPBoxSound::HoldSwing, by RPBoxPunch::EKind
static const int SWING_SES[] = {0, 1, 0, 3, 2, 0};
//! Effect (EHit) by strength of the hit, see RPBoxArm::GetHitStrength
static const int HIT_EFFECTS[] = {0, 0, 1, 2, 2};

//! Distance from the body to the life ring in the own view, X is not used
static const nw4r::math::_VEC2 RING_OFFSET = {0.0f, 60.0f};

/**
 * @brief Times of the life rings (in frames)
 */
enum {
    RING_FRAMES = 160,    //!< Time until the rings go away after damage
    RING_FADE_START = 80, //!< Time that the filled rings stay before they fade
};
//! The rings stay in the fight when this health or less is left
static const f32 RING_STAY_HEALTH = 0.3f;

/**
 * @brief Sounds of RPBoxSound::PlayGroupSe
 */
enum {
    SE_DODGE = 4,
    SE_FALL = 5,
    SE_TRAINER_HIT = 6,    //!< The trainer was hit
    SE_TRAINER_FOUL = 7,   //!< A mitt was hit that was not held out
    SE_TRAINER_PRAISE = 8, //!< A mitt was hit that was held out
};
//! Time from the hit to the voice of the trainer (in frames)
static const int SE_DELAY = 2;

//! Sound of RPBoxSound::HoldSwing for a counter after a dodge
static const int SE_SWING_COUNTER = 4;

/**
 * @brief Sounds of RPBoxSound::PlayHit
 */
enum {
    SE_HIT_GUARD,
    SE_HIT_SMALL,
    SE_HIT_MIDDLE,
    SE_HIT_BIG,
    SE_HIT_COUNTER,
    SE_HIT_BODY,
    SE_HIT_MITT,
    SE_HIT_MITT_FOUL, //!< Mitt that was not held out
    SE_HIT_TRAINER,
    SE_HIT_SANDBAG,
    SE_HIT_SANDBAG_CRASH,
};

//! Trails by color of the glove
static const char* sTailNames[][2] = {
    {"Box_glovetail01_blue", "Box_glovetail02_blue"},
    {"Box_glovetail01_red", "Box_glovetail02_red"},
    {"Box_glovetail01_green", "Box_glovetail02_green"},
    {"Box_glovetail01_yellow", "Box_glovetail02_yellow"},
    {"Box_glovetail01_white", "Box_glovetail02_white"}};
//! By number of the boxer
static const char* sAfterImageNames[] = {
    "Box_afterimage01_blue", "Box_afterimage01_red", "Box_afterimage01_red"};
//! By color and EHit, see GetHitColor
static const char* sHitNames[][8] = {
    {"Box_hit01_blue", "Box_hit02_blue", "Box_hit03_blue", "Box_guard01_blue",
     "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01", "Box_sandbag_crash"},
    {"Box_hit01_red", "Box_hit02_red", "Box_hit03_red", "Box_guard01_red",
     "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01", "Box_sandbag_crash"},
    {"Box_hit01_yellow", "Box_hit02_yellow", "Box_hit03_yellow",
     "Box_guard01_blue", "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01",
     "Box_sandbag_crash"}};
//! Second effect of a strong hit, by color
static const char* sStrongHitNames[] = {"Box_hit04_blue", "Box_hit04_red",
                                        "Box_hit04_yellow"};
//! One view or split screen, then 4:3 or 16:9
static const char* sDamageLineNames[][2] = {
    {"Box_damageline_1p_s", "Box_damageline_1p_w"},
    {"Box_damageline_vs_s", "Box_damageline_vs_w"}};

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
 * @brief Moves a point along a vector
 */
static inline void AddScaled(nw4r::math::VEC3* pOut,
                             const nw4r::math::VEC3* pBase,
                             const nw4r::math::VEC3* pVec, f32 scale) {
    pOut->x = pVec->x * scale + pBase->x;
    pOut->y = pVec->y * scale + pBase->y;
    pOut->z = pVec->z * scale + pBase->z;
}

/**
 * @brief Tests whether the life rings are out of use
 */
BOOL RPBoxEffect::IsRingWait() const {
    return mRingMgr.GetState() == ERing_Wait;
}

/**
 * @brief Ends the life rings
 */
void RPBoxEffect::Exit() {
    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i]->Exit();
        }
    }
}

/**
 * @brief Draws the lights of each life ring only in the view of that ring
 *
 * @param view View that is drawn now
 */
void RPBoxEffect::UserDraw(int view) {
    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER && mIsRingBusy) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i]->SetDraw(mRingViews[i] == view);
        }
    }
}

/**
 * @brief Shows, moves and hides the life rings
 * @details Damage in the fight shows the rings. They go away about RING_FRAMES
 * later, but stay while little health is left and while the boxer is down.
 * When it gets up, they fill again and then fade out.
 */
void RPBoxEffect::CalcRing() {
    if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
        return;
    }

    bool isBusy = false;
    RPBoxCondition* pCondition = mpBoxer->mpCondition;
    // Health before and after the change, as the rings show it
    f32 rate = pCondition->mRingScale;
    f32 prev = pCondition->mPrevHealth;
    f32 health = pCondition->mHealth;
    f32 from = prev * rate;
    f32 to = health * rate;
    if (mpRings[0]->GetState() != RPBoxLifeRing::EState_None ||
        mpRings[1]->GetState() != RPBoxLifeRing::EState_None) {
        isBusy = true;
    }
    mIsRingBusy = isBusy;

    // Decide what the rings do in this frame
    BOOL isDamage = mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Hit) &&
                    (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                     RPBoxDirector::EStatus_Fight);
    BOOL isDownStart = mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_DownStart);

    BOOL isShow = FALSE;
    BOOL isHide = FALSE;
    BOOL isFade = FALSE;

    mRingMgr.Calc();

    switch (mRingMgr.GetState()) {
    case ERing_Wait:
        if (isDamage) {
            mRingTimer = RING_FRAMES;
            unk313E = 0;
            mRingMgr.ChangeState(ERing_Show);
            isShow = TRUE;
        }
        break;

    case ERing_Show:
        if (isDamage || isDownStart) {
            mRingTimer = RING_FRAMES;
            isShow = TRUE;
        } else if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_GetUpStart)) {
            // The rings fill again, and the audience cheers
            isShow = TRUE;
            RPBoxScene::GetInstance()->GetSound()->PlayCheer(8);
        } else {
            if (mpBoxer->mActionMgr.GetState() == RPBoxBoxer::EAction_GetUp) {
                if (!mIsRingBusy) {
                    mRingMgr.ChangeState(ERing_Fade);
                }
            } else if (mpBoxer->mActionMgr.GetState() ==
                           RPBoxBoxer::EAction_Fight ||
                       mpBoxer->mActionMgr.GetState() ==
                           RPBoxBoxer::EAction_Hit) {
                // With less health the rings stay
                if (to > RING_STAY_HEALTH) {
                    if (mRingTimer != 0) {
                        mRingTimer--;
                    }
                    if (mRingTimer == 0 && !mIsRingBusy) {
                        isHide = TRUE;
                    }
                }
            } else if (mpBoxer->mActionMgr.GetState() !=
                       RPBoxBoxer::EAction_Down) {
                isHide = TRUE;
            }
        }
        break;

    case ERing_Fade:
        if (static_cast<u32>(mRingMgr.GetFrame()) != 0) {
            if (static_cast<u32>(mRingMgr.GetFrame()) == RING_FADE_START) {
                isFade = TRUE;
            } else if (static_cast<u32>(mRingMgr.GetFrame()) >
                           RING_FADE_START &&
                       !mIsRingBusy) {
                mRingMgr.ChangeState(ERing_Wait);
            }
        }

        if (mpBoxer->mActionMgr.GetState() != RPBoxBoxer::EAction_Fight &&
            mpBoxer->mActionMgr.GetState() != RPBoxBoxer::EAction_GetUp) {
            isHide = TRUE;
        }
        break;
    }

    if (isHide) {
        mRingMgr.ChangeState(ERing_Wait);
    }

    // Ring 0 is on the left of the body in the view of this boxer. Ring 1 is on
    // the right of the head in the view of the opponent
    for (int i = 0; i < RING_MAX; i++) {
        int view = -1;
        if (i == 0) {
            view = mpBoxer->mView3D;
        } else if (mpBoxer->mpOpponent != NULL) {
            view = mpBoxer->mpOpponent->mView3D;
        }

        if (view != -1) {
            f32 offset = i == 0 ? -120.0f : 100.0f;
            RPGrpView* pView =
                RPBoxScene::GetInstance()->GetView(static_cast<u8>(view));

            nw4r::math::VEC3 screen;
            pView->GetWorldToScreen(
                &screen, i == 0 ? mpBoxer->mpBody->mpRigidBody->mPos
                                : mpBoxer->mpHead->mpRigidBody->mPos);

            nw4r::math::VEC2 pos;
            pos.x = screen.x;
            pos.y = screen.y + (i == 0 ? RING_OFFSET.y : 0.0f);

            // A ring that is shown follows its target slowly
            if (mRingMgr.GetState() == ERing_Wait) {
                mRingPos[i].x = pos.x;
                mRingPos[i].y = pos.y;
                mRingDist = 0.0f;
            } else {
                nw4r::math::VEC2 diff(mRingPos[i].x - pos.x,
                                      mRingPos[i].y - pos.y);
                f32 dist = nw4r::math::VEC2Len(&diff);
                f32 rate = mRingDist < dist ? 0.05f : 0.1f;
                mRingPos[i].x = RPBoxLerp(rate, mRingPos[i].x, pos.x);
                mRingPos[i].y = RPBoxLerp(rate, mRingPos[i].y, pos.y);
                mRingDist = dist;
            }

            nw4r::math::VEC2 ringPos;
            ringPos.x = mRingPos[i].x;
            ringPos.y = mRingPos[i].y;
            mpRings[i]->SetPos(pView, ringPos, offset);
            mpRings[i]->SetScale(1.0f);

            // The replay hides the rings
            if (!RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4() &&
                RPBoxScene::GetInstance()->GetMain()->IsReplay()) {
                mpRings[i]->Hide(FALSE);
            } else if (isShow) {
                mRingViews[i] = view;
                mpRings[i]->Show(from, to);
            } else if (isHide) {
                mpRings[i]->Hide(FALSE);
            } else if (isFade) {
                mpRings[i]->Hide(TRUE);
            }
        }

        // With two players, the sounds come from the sides
        int sound = RPBoxLifeRing::ESound_Center;
        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Versus) {
            sound = RPBoxLifeRing::ESound_Split;
        }
        mpRings[i]->Calc(sound);
    }
}

/**
 * @brief Gets the color of the hits
 *
 * @return Index of the opponent, whose color the hits have. 2 (yellow) when one
 * of the two is the trainer, 0 (blue) without an opponent.
 */
inline int RPBoxEffect::GetHitColor() const {
    if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
        return 2;
    }
    if (mpBoxer->mpOpponent != NULL) {
        if (mpBoxer->mpOpponent->mNo != RPBoxObjManager::BOXER_TRAINER) {
            return mpBoxer->mpOpponent->mSlot;
        }
        return 2;
    }
    return 0;
}

/**
 * @brief Creates the effects of a frame, and updates the lasting ones
 * @bug The second effect of a strong hit is always the yellow one, because its
 * table is read with the hit (EHit_Strong) instead of the color. In a match it
 * should be blue or red. Only on the trainer yellow is right.
 *
 * @param rFrame Effects of the frame
 */
void RPBoxEffect::CalcEffect(const Frame& rFrame) {
    RPBoxGlove* pGlove = mpBoxer->mpGlove;

    nw4r::math::MTX34 head;
    pGlove->GetHeadMtx(&head);

    // Sweat from the head, more of it with less health
    if (rFrame.flags & EFlag_SweatLoop) {
        mpSweat->create();
        mpSweat->setMtx(head);

        f32 power = nw4r::math::VEC3Len(&rFrame.dir);
        mpSweat->setPowerSpecDir(power);
        if (power > 0.0f) {
            nw4r::math::VEC3 dir;
            nw4r::math::VEC3Scale(&dir, &rFrame.dir, 1.0f / power);
            mpSweat->setSpecDir(dir);
        }
        mpSweat->setEmitRatio(RPBoxLerp(rFrame.sweatRatio, 0.005f, 0.6f));
        mpSweat->update();
    }

    // Burst of sweat from a hit
    if (rFrame.flags & EFlag_Sweat) {
        f32 ratio = RPBoxLerp(rFrame.sweatPower, 25.0f, 60.0f);
        f32 power = RPBoxLerp(rFrame.sweatPower, 0.7f, 1.2f);
        f32 spec = RPBoxLerp(rFrame.sweatPower, 0.3f, 0.7f);

        RPSysEffect effect("Box_sweat_1time01", 0, 0);
        effect.create();
        effect.setMtx(head);
        effect.setEmitRatio(ratio);
        effect.setPowerRadiationDir(power);
        effect.setPowerSpecDir(spec);
        effect.update();
    }

    // After images of a dodge
    if (rFrame.flags & EFlag_AfterImage) {
        mpAfterImage->create();
    }
    if (rFrame.flags & EFlag_AfterImage2) {
        mpAfterImage2->create();
    }

    nw4r::math::MTX34 chest;
    pGlove->GetChestMtx(&chest);
    mpAfterImage->setMtx(chest);
    mpAfterImage2->setMtx(chest);
    mpAfterImage->update();
    mpAfterImage2->update();

    // Effect at the head of a boxer on the floor
    if (rFrame.flags & EFlag_Indistinct) {
        nw4r::math::MTX34 mtx;
        pGlove->GetHeadModelMtx(&mtx);
        mpIndistinct->create();
        mpIndistinct->setMtx(mtx);
        nw4r::math::VEC2 scale(1.4f, 1.4f);
        mpIndistinct->setParticleScale(scale);
        mpIndistinct->update();
    } else if (rFrame.flags & EFlag_Replay) {
        mpIndistinct->forceKill();
    } else {
        mpIndistinct->fade();
    }

    // Trails and hits of the hands
    for (int i = 0; i < SIDE_MAX; i++) {
        for (int j = 0; j < TAIL_MAX; j++) {
            int tail = i + pGlove->mColor * SIDE_MAX;

            if (rFrame.flags & TAIL_START_FLAGS[i][j]) {
                mpTails[tail][j]->create();
            }

            if ((rFrame.flags & TAIL_FLAGS[i][j]) ||
                (rFrame.flags & TAIL_START_FLAGS[i][j])) {
                nw4r::math::MTX34 hand;
                pGlove->GetHandMtx(static_cast<u8>(i), &hand);
                mpTails[tail][j]->create();
                mpTails[tail][j]->setMtx(hand);
                mpTails[tail][j]->update();
            } else {
                mpTails[tail][j]->fade();
            }
        }

        if (rFrame.hits[i] != EHit_None) {
            RPSysEffect effect(sHitNames[GetHitColor()][rFrame.hits[i]], 0, 0);
            effect.create();
            effect.setMtx(rFrame.mtxs[i]);
            effect.update();

            if (rFrame.hits[i] == EHit_Strong) {
                RPSysEffect strong(sStrongHitNames[rFrame.hits[i]], 0, 0);
                strong.create();
                strong.setMtx(rFrame.mtxs[i]);
                strong.update();
            }
        }
    }

    // Lines in the 2D view of the boxer
    if ((rFrame.flags & EFlag_DamageLine) && mpBoxer->mView2D != -1) {
        RPSysEffect effect(
            sDamageLineNames[RPBoxScene::GetInstance()
                                         ->GetCameraChanger()
                                         ->GetSplit() ==
                                     RPBoxCameraChanger::ESplit_Whole
                                 ? 0
                                 : 1][EGG::Screen::GetTVMode()],
            RPBoxScene::GetInstance()
                ->GetView(static_cast<u8>(mpBoxer->mView2D))
                ->GetDrawScene(),
            0);
        effect.create();
        effect.update();
    }
}

/**
 * @brief Stores the effects of the collected frames for the replay
 * @details Only the sweat, the trails and the hits are stored.
 * @bug Slow motion loses effects of the replay in two ways. When several frames
 * have collected, each one clears the entry again, so only the last remains.
 * And Calc drops all of them when the effect system runs in a frame without a
 * new replay entry, since the two do not count in step.
 *
 * @param index Index of the replay entry
 */
void RPBoxEffect::StoreReplay(int index) {
    for (int i = 0; i < mFrameNum + 1; i++) {
        const Frame* pSrc = &mFrames[i];
        Frame* pDst = &mpReplay[index];
        pDst->Reset();
        u32 flags = pSrc->flags;

        if (flags & EFlag_Sweat) {
            pDst->flags |= EFlag_Sweat;
            pDst->sweatPower = pSrc->sweatPower;
        }
        if (flags & EFlag_SweatLoop) {
            pDst->flags |= EFlag_SweatLoop;
            pDst->dir.x = pSrc->dir.x;
            pDst->dir.y = pSrc->dir.y;
            pDst->dir.z = pSrc->dir.z;
            pDst->sweatRatio = pSrc->sweatRatio;
        }

        for (int j = 0; j < SIDE_MAX; j++) {
            for (int k = 0; k < TAIL_MAX; k++) {
                if (flags & TAIL_START_FLAGS[j][k]) {
                    pDst->flags |= TAIL_START_FLAGS[j][k];
                }
                if (flags & TAIL_FLAGS[j][k]) {
                    pDst->flags |= TAIL_FLAGS[j][k];
                }
            }

            if (pSrc->hits[j] != EHit_None) {
                pDst->hits[j] = pSrc->hits[j];
                nw4r::math::MTX34Copy(&pDst->mtxs[j], &pSrc->mtxs[j]);
            }
        }
    }

    mReplayIndex = index;

    // Clear old effects from the next entries. In slow motion some of them get
    // skipped, see the bug
    for (u32 i = 1; i < 16; i++) {
        int next = index + i;
        mpReplay[next % RPBoxReplay::FRAME_MAX].Reset();
    }
}

/**
 * @brief Plays the sounds of the boxer, and creates or collects the effects
 * @details Also called while the replay plays. Then the effects come from the
 * replay buffer.
 */
void RPBoxEffect::Calc() {
    // Voice of the trainer, a little after the hit
    if (mSeTimer != 0) {
        mSeTimer--;
        if (mSeTimer == 0) {
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(mSe, -1);
        }
    }

    // The speed of the sweat is half the movement of the head
    Frame frame;
    frame.Reset();
    nw4r::math::VEC3Scale(&frame.dir, &mpBoxer->mpHead->mMove, 0.5f);

    if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Hit)) {
        if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
            mSe = SE_TRAINER_HIT;
            mSeTimer = SE_DELAY;
        } else {
            frame.flags |= EFlag_Sweat;
        }
    }
    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER &&
        !mpBoxer->IsTraining()) {
        frame.flags |= EFlag_SweatLoop;
    }

    RPBoxScene::GetInstance()->GetSound()->SetPos(
        mpBoxer->mSlot, &mpBoxer->mpHead->mpRigidBody->mPos);

    // Voice of a tired boxer, by sex. Never happens
    if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_TiredStart)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
            static_cast<u16>(RPBoxScene::GetInstance()
                                 ->GetObjManager()
                                 ->GetMiiManager()
                                 ->GetKokeshi(mpBoxer->mpGlove->mMiiNo)
                                 ->GetAdditionalInfo()
                                 .sex) != 0,
            mpBoxer->mSlot);
    }

    // Moves of the body
    if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_DodgeStart)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(SE_DODGE,
                                                           mpBoxer->mSlot);
    }
    if (mpBoxer->mpWeave->mMoveLength > 0.0f) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
            0, mpBoxer->mSlot, mpBoxer->mpWeave->mMoveLength);
    }
    if (!RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4() &&
        mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_OnFloor)) {
        frame.flags |= EFlag_Indistinct;
    }
    if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_LeavePunch)) {
        if (mpBoxer->mIsPlayer && mpBoxer->mpOpponent != NULL &&
            mpBoxer->mpOpponent->mIsPlayer) {
            frame.flags |= EFlag_AfterImage2;
        } else {
            frame.flags |= EFlag_AfterImage;
        }
    }
    if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_FloorFirst)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(SE_FALL,
                                                           mpBoxer->mSlot);
    }

    // Trails, swings and hits of the arms
    BOOL isFight =
        mpBoxer->mActionMgr.GetState() == RPBoxBoxer::EAction_Fight ||
        mpBoxer->mActionMgr.GetState() == RPBoxBoxer::EAction_Stand;

    for (int i = 0; i < SIDE_MAX; i++) {
        RPBoxScene::GetInstance()->GetSound()->SetArmPos(
            mpBoxer->mSlot, i, &mpBoxer->mpArms[i]->mpRigidBody->mPos);

        RPBoxArm* pArm = mpBoxer->GetSideArm(i);

        if (pArm->IsState(RPBoxArm::EIs_PunchStart) && isFight) {
            if (pArm->GetPunchKind() == RPBoxPunch::EKind_Jab) {
                frame.flags |= TAIL_START_FLAGS[i][0];
            } else if (pArm->GetPunchKind() == RPBoxPunch::EKind_Hook ||
                       pArm->GetPunchKind() == RPBoxPunch::EKind_Uppercut ||
                       pArm->GetPunchKind() == RPBoxPunch::EKind_Straight ||
                       pArm->GetPunchKind() == RPBoxPunch::EKind_BodyBlow) {
                frame.flags |= TAIL_START_FLAGS[i][1];
            }
        }

        if (pArm->IsState(RPBoxArm::EIs_Punch)) {
            int se = SWING_SES[pArm->GetPunchKind()];
            // Counter after a dodge
            if (pArm->mPunch.mFlags & RPBoxPunch::EFlag_DodgeCounter) {
                se = SE_SWING_COUNTER;
            }
            RPBoxScene::GetInstance()->GetSound()->HoldSwing(
                mpBoxer->mSlot, i, se, mpBoxer->IsTraining(),
                Clamp(pArm->mPunch.mPower));

            if (isFight) {
                if (pArm->GetPunchKind() == RPBoxPunch::EKind_Jab) {
                    frame.flags |= TAIL_FLAGS[i][0];
                } else if (pArm->GetPunchKind() == RPBoxPunch::EKind_Hook ||
                           pArm->GetPunchKind() == RPBoxPunch::EKind_Uppercut ||
                           pArm->GetPunchKind() == RPBoxPunch::EKind_Straight ||
                           pArm->GetPunchKind() == RPBoxPunch::EKind_BodyBlow) {
                    frame.flags |= TAIL_FLAGS[i][1];
                }
            }
        }

        // What the punch met in this frame
        int hit = EHit_None;
        if (pArm->IsFlag2(RPBoxArm::EFlag2_Result)) {
            int strength = pArm->mPunch.mStrength;
            f32 power = pArm->mPunch.mPower * pArm->mPunch.mHitPower;

            switch (pArm->mPunch.mResult) {
            case RPBoxPunch::EResult_Head:
            case RPBoxPunch::EResult_Body:
                if (mpBoxer->mpOpponent != NULL &&
                    mpBoxer->mpOpponent->mNo ==
                        RPBoxObjManager::BOXER_TRAINER) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, SE_HIT_TRAINER, power);
                } else {
                    int se = SE_HIT_SMALL;
                    if (strength == 4) {
                        se = SE_HIT_COUNTER;
                    } else if (pArm->mPunch.mResult ==
                               RPBoxPunch::EResult_Body) {
                        se = SE_HIT_BODY;
                    } else if (strength == 2) {
                        se = SE_HIT_MIDDLE;
                    } else if (strength == 3) {
                        se = SE_HIT_BIG;
                    }
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, se, power);
                }
                break;

            case RPBoxPunch::EResult_Glove:
            case RPBoxPunch::EResult_MeetPunch:
                if (pArm->IsFlag2(RPBoxArm::EFlag2_Exhausted)) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, SE_HIT_GUARD, power);
                    hit = EHit_Paling;
                } else {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, SE_HIT_GUARD, power);
                    hit = EHit_Guard;
                }
                break;

            case RPBoxPunch::EResult_Sandbag: {
                BOOL isCrash = pArm->IsCrash();
                hit = EHit_Sandbag + isCrash;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, SE_HIT_SANDBAG, power);
                if (isCrash) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, SE_HIT_SANDBAG_CRASH, power);
                }
                break;
            }

            // Mitt that is held out
            case RPBoxPunch::EResult_Mitt:
                mSe = SE_TRAINER_PRAISE;
                mSeTimer = SE_DELAY;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, SE_HIT_MITT, power);
                break;

            // Mitt that is not held out
            case RPBoxPunch::EResult_MittFoul:
                mSe = SE_TRAINER_FOUL;
                mSeTimer = SE_DELAY;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, SE_HIT_MITT_FOUL, power);
                break;
            }

            if (pArm->mPunch.mResult == RPBoxPunch::EResult_Head ||
                pArm->mPunch.mResult == RPBoxPunch::EResult_Body ||
                pArm->mPunch.mResult == RPBoxPunch::EResult_MittFoul) {
                hit = HIT_EFFECTS[strength];
            }
        }

        if (pArm->mFlags2 & RPBoxArm::EFlag2_MittHit) {
            hit = EHit_Mitt;
        }

        // Place the effect at the contact, or at the hand with the mitt
        if (hit != EHit_None) {
            if (hit != EHit_Mitt) {
                nw4r::math::MTX34Copy(&frame.mtxs[i], &pArm->mMtx);

                nw4r::math::VEC3 z;
                z.x = frame.mtxs[i]._02;
                z.y = frame.mtxs[i]._12;
                z.z = frame.mtxs[i]._22;
                nw4r::math::VEC3 pos;
                AddScaled(&pos, &pArm->mPunch.mHitPos, &z, -1.0f);
                nw4r::math::MTX34* pMtx = &frame.mtxs[i];
                pMtx->_03 = pos.x;
                pMtx->_13 = pos.y;
                pMtx->_23 = pos.z;
            } else {
                mpBoxer->mpGlove->GetHandMtx(static_cast<u8>(i),
                                             &frame.mtxs[i]);
            }

            nw4r::math::MTX34 scale;
            f32 size = HIT_SCALES[hit];
            PSMTXScale(scale, size, size, size);
            PSMTXConcat(frame.mtxs[i], scale, frame.mtxs[i]);
        }

        frame.hits[i] = hit;
    }

    for (int i = 0; i < 2; i++) {
        if (mpBoxer->mpLegs[i]->mLandPower > 0.0f) {
            RPBoxScene::GetInstance()->GetSound()->PlayStep(
                mpBoxer->mSlot, mpBoxer->IsTraining(),
                mpBoxer->mpLegs[i]->mLandPower);
        }
    }

    if ((mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Hit) ||
         mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_HitBall)) &&
        mpBoxer->mView2D != -1) {
        frame.flags |= EFlag_DamageLine;
    }

    frame.sweatRatio = 1.0f - mpBoxer->mpCondition->mHealth;
    f32 down = mpBoxer->mpCondition->mDownRatio;
    frame.sweatPower = RPBoxLerp(0.6f, 1.0f - down, mpBoxer->mHitPower);

    // Collect the frames until the effect system runs, then create all effects
    if (!RPBoxScene::GetInstance()->GetMain()->IsReplay()) {
        mFrames[mFrameNum] = frame;

        if (RPBoxScene::GetInstance()->getEffectCreator()->isSlowEffect()) {
            for (int i = 0; i < mFrameNum + 1; i++) {
                CalcEffect(mFrames[i]);
            }

            RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
            if (pReplay->IsFlag(RPBoxReplay::EFlag_NewFrame)) {
                StoreReplay(pReplay->mIndex);
            }
            mFrameNum = 0;
        } else {
            mFrameNum++;
            if (mFrameNum >= FRAME_MAX) {
                mFrameNum = FRAME_MAX - 1;
            }
        }
    } else if (RPBoxScene::GetInstance()->getEffectCreator()->isSlowEffect()) {
        RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
        if (pReplay->IsPlay() && !pReplay->IsFlag(RPBoxReplay::EFlag_KeepEnd)) {
            Frame replay = mpReplay[static_cast<int>(pReplay->mPlayIndex)];
            replay.flags |= EFlag_Replay;
            CalcEffect(replay);
        } else {
            Frame empty;
            empty.Reset();
            CalcEffect(empty);
        }
    }
}

/**
 * @brief Resets the life rings, the sweat loop and the replay buffer
 */
void RPBoxEffect::Reset() {
    mSeTimer = 0;
    mSe = 0;
    mpSweat->forceKill();

    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i]->Reset();
            mRingViews[i] = 0;
            mRingPos[i].x = mRingPos[i].y = 0.0f;
        }
    }

    mRingTimer = 0;
    mIsRingBusy = false;
    unk313E = 0;
    mRingDist = 0.0f;
    mRingMgr.Reset(ERing_Wait);

    nw4r::math::MTX34Identity(&unk30DC);
    unk310C.x = RPUtlDohMath::VEC3_ZERO.x;
    unk310C.y = RPUtlDohMath::VEC3_ZERO.y;
    unk310C.z = RPUtlDohMath::VEC3_ZERO.z;

    mFrameNum = 0;
    for (int i = 0; i < RPBoxReplay::FRAME_MAX; i++) {
        mpReplay[i].Reset();
    }
    mReplayIndex = RPBoxReplay::FRAME_MAX;
}

/**
 * @brief Creates the lasting effects, the life rings and the replay buffer
 */
void RPBoxEffect::LoadResource() {
    for (int i = 0; i < COLOR_MAX; i++) {
        for (int j = 0; j < TAIL_MAX; j++) {
            mpTails[i * SIDE_MAX][j] = new RPSysEffect(sTailNames[i][j], 0, 0);
            mpTails[i * SIDE_MAX + 1][j] =
                new RPSysEffect(sTailNames[i][j], 0, 0);
        }
    }

    mpAfterImage = new RPSysEffect(sAfterImageNames[mpBoxer->mNo], 0, 0);
    mpAfterImage2 = new RPSysEffect("Box_afterimage02", 0, 0);
    mpSweat = new RPSysEffect("Box_sweat_loop01", 0, 0);
    mpIndistinct = new RPSysEffect("Box_indistinct01", 0, 0);

    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i] = new RPBoxLifeRing();
            mpRings[i]->LoadResource(0, mpBoxer->mSlot != 0);
        }
    }

    mpReplay = new Frame[RPBoxReplay::FRAME_MAX];
}

RPBoxEffect::~RPBoxEffect() {}

/**
 * @brief Constructor
 * @details Clears only the first half of mpTails. LoadResource sets them all.
 *
 * @param pBoxer Owner
 */
RPBoxEffect::RPBoxEffect(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mpReplay(NULL) {
    for (int i = 0; i < COLOR_MAX; i++) {
        for (int j = 0; j < TAIL_MAX; j++) {
            mpTails[i][j] = NULL;
        }
    }

    mpAfterImage = NULL;
    mpSweat = NULL;
    for (int i = 0; i < RING_MAX; i++) {
        mpRings[i] = NULL;
    }

    mRingTimer = 0;
    mIsRingBusy = false;
    mRingDist = 0.0f;
    unk313E = 0;
}
