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

//! Scales of the effects of a hit
static const f32 HIT_SCALES[] = {2.0f, 2.0f, 1.8f, 2.0f,
                                 1.0f, 2.0f, 2.0f, 1.0f};

const u32 RPBoxEffect::TAIL_START_FLAGS[SIDE_MAX][TAIL_MAX] = {
    {1 << 2, 1 << 3}, {1 << 4, 1 << 5}};
const u32 RPBoxEffect::TAIL_FLAGS[SIDE_MAX][TAIL_MAX] = {{1 << 6, 1 << 7},
                                                         {1 << 8, 1 << 9}};

//! Sounds of the kinds of punches. The last entry is never used, and its value
//! could also be alignment.
static const int SWING_SES[] = {0, 1, 0, 3, 2, 0};
//! Effects of the strengths of a hit
static const int HIT_EFFECTS[] = {0, 0, 1, 2, 2};

//! Distance from the boxer to the life ring
static const nw4r::math::_VEC2 RING_OFFSET = {0.0f, 60.0f};

static const char* sTailNames[][2] = {
    {"Box_glovetail01_blue", "Box_glovetail02_blue"},
    {"Box_glovetail01_red", "Box_glovetail02_red"},
    {"Box_glovetail01_green", "Box_glovetail02_green"},
    {"Box_glovetail01_yellow", "Box_glovetail02_yellow"},
    {"Box_glovetail01_white", "Box_glovetail02_white"}};
static const char* sAfterImageNames[] = {
    "Box_afterimage01_blue", "Box_afterimage01_red", "Box_afterimage01_red"};
static const char* sHitNames[][8] = {
    {"Box_hit01_blue", "Box_hit02_blue", "Box_hit03_blue", "Box_guard01_blue",
     "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01", "Box_sandbag_crash"},
    {"Box_hit01_red", "Box_hit02_red", "Box_hit03_red", "Box_guard01_red",
     "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01", "Box_sandbag_crash"},
    {"Box_hit01_yellow", "Box_hit02_yellow", "Box_hit03_yellow",
     "Box_guard01_blue", "Box_mitt_hit", "Box_paling01", "Box_sandbag_hit01",
     "Box_sandbag_crash"}};
static const char* sStrongHitNames[] = {"Box_hit04_blue", "Box_hit04_red",
                                        "Box_hit04_yellow"};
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

BOOL RPBoxEffect::IsRingWait() const {
    return mRingMgr.GetState() == ERing_Wait;
}

void RPBoxEffect::Exit() {
    if (mpBoxer->mNo != 2) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i]->Exit();
        }
    }
}

void RPBoxEffect::UserDraw(int view) {
    if (mpBoxer->mNo != 2 && mIsRingBusy) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i]->SetDraw(mRingViews[i] == view);
        }
    }
}

void RPBoxEffect::CalcRing() {
    if (mpBoxer->mNo == 2) {
        return;
    }

    bool isBusy = false;
    RPBoxCondition* pCondition = mpBoxer->mpCondition;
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

    BOOL isDamage = mpBoxer->IsAction(13) &&
                    (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                     RPBoxDirector::EStatus_Fight);
    BOOL isAction7 = mpBoxer->IsAction(7);

    BOOL isShow = FALSE;
    BOOL isHide = FALSE;
    BOOL isFade = FALSE;

    mRingMgr.Calc();

    switch (mRingMgr.GetState()) {
    case ERing_Wait:
        if (isDamage) {
            mRingTimer = 160;
            unk313E = 0;
            mRingMgr.ChangeState(ERing_Show);
            isShow = TRUE;
        }
        break;

    case ERing_Show:
        if (isDamage || isAction7) {
            mRingTimer = 160;
            isShow = TRUE;
        } else if (mpBoxer->IsAction(10)) {
            isShow = TRUE;
            RPBoxScene::GetInstance()->GetSound()->PlayCheer(8);
        } else {
            if (mpBoxer->mActionMgr.GetState() == 5) {
                if (!mIsRingBusy) {
                    mRingMgr.ChangeState(ERing_Fade);
                }
            } else if (mpBoxer->mActionMgr.GetState() == 1 ||
                       mpBoxer->mActionMgr.GetState() == 2) {
                if (to > 0.3f) {
                    if (mRingTimer != 0) {
                        mRingTimer--;
                    }
                    if (mRingTimer == 0 && !mIsRingBusy) {
                        isHide = TRUE;
                    }
                }
            } else if (mpBoxer->mActionMgr.GetState() != 4) {
                isHide = TRUE;
            }
        }
        break;

    case ERing_Fade:
        if (static_cast<u32>(mRingMgr.GetFrame()) != 0) {
            if (static_cast<u32>(mRingMgr.GetFrame()) == 80) {
                isFade = TRUE;
            } else if (static_cast<u32>(mRingMgr.GetFrame()) > 80 &&
                       !mIsRingBusy) {
                mRingMgr.ChangeState(ERing_Wait);
            }
        }

        if (mpBoxer->mActionMgr.GetState() != 1 &&
            mpBoxer->mActionMgr.GetState() != 5) {
            isHide = TRUE;
        }
        break;
    }

    if (isHide) {
        mRingMgr.ChangeState(ERing_Wait);
    }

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

        int sound = RPBoxLifeRing::ESound_1;
        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Versus) {
            sound = RPBoxLifeRing::ESound_0;
        }
        mpRings[i]->Calc(sound);
    }
}

inline int RPBoxEffect::GetHitColor() const {
    if (mpBoxer->mNo == 2) {
        return 2;
    }
    if (mpBoxer->mpOpponent != NULL) {
        if (mpBoxer->mpOpponent->mNo != 2) {
            return mpBoxer->mpOpponent->mSlot;
        }
        return 2;
    }
    return 0;
}

void RPBoxEffect::CalcEffect(const Frame& rFrame) {
    RPBoxGlove* pGlove = mpBoxer->mpGlove;

    nw4r::math::MTX34 head;
    pGlove->GetHeadMtx(&head);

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
                // The original really uses the hit instead of the color
                RPSysEffect strong(sStrongHitNames[rFrame.hits[i]], 0, 0);
                strong.create();
                strong.setMtx(rFrame.mtxs[i]);
                strong.update();
            }
        }
    }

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

    for (u32 i = 1; i < 16; i++) {
        int next = index + i;
        mpReplay[next % RPBoxReplay::FRAME_MAX].Reset();
    }
}

void RPBoxEffect::Calc() {
    if (mSeTimer != 0) {
        mSeTimer--;
        if (mSeTimer == 0) {
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(mSe, -1);
        }
    }

    Frame frame;
    frame.Reset();
    nw4r::math::VEC3Scale(&frame.dir, &mpBoxer->mpHead->mMove, 0.5f);

    if (mpBoxer->IsAction(13)) {
        if (mpBoxer->mNo == 2) {
            mSe = 6;
            mSeTimer = 2;
        } else {
            frame.flags |= EFlag_Sweat;
        }
    }
    if (mpBoxer->mNo != 2 && !mpBoxer->IsTraining()) {
        frame.flags |= EFlag_SweatLoop;
    }

    RPBoxScene::GetInstance()->GetSound()->SetPos(
        mpBoxer->mSlot, &mpBoxer->mpHead->mpRigidBody->mPos);

    if (mpBoxer->IsAction(19)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
            static_cast<u16>(RPBoxScene::GetInstance()
                                 ->GetObjManager()
                                 ->GetMiiManager()
                                 ->GetKokeshi(mpBoxer->mpGlove->mMiiNo)
                                 ->GetAdditionalInfo()
                                 .sex) != 0,
            mpBoxer->mSlot);
    }
    if (mpBoxer->IsAction(4)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(4, mpBoxer->mSlot);
    }
    if (mpBoxer->mpWeave->mMoveLength > 0.0f) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
            0, mpBoxer->mSlot, mpBoxer->mpWeave->mMoveLength);
    }
    if (!RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4() &&
        mpBoxer->IsAction(9)) {
        frame.flags |= EFlag_Indistinct;
    }
    if (mpBoxer->IsAction(6)) {
        if (mpBoxer->mIsPlayer && mpBoxer->mpOpponent != NULL &&
            mpBoxer->mpOpponent->mIsPlayer) {
            frame.flags |= EFlag_AfterImage2;
        } else {
            frame.flags |= EFlag_AfterImage;
        }
    }
    if (mpBoxer->IsAction(36)) {
        RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(5, mpBoxer->mSlot);
    }

    BOOL isFight = mpBoxer->mActionMgr.GetState() == 1 ||
                   mpBoxer->mActionMgr.GetState() == 6;

    for (int i = 0; i < SIDE_MAX; i++) {
        RPBoxScene::GetInstance()->GetSound()->SetArmPos(
            mpBoxer->mSlot, i, &mpBoxer->mpArms[i]->mpRigidBody->mPos);

        RPBoxArm* pArm = mpBoxer->GetSideArm(i);

        if (pArm->IsState(RPBoxArm::EIs_PunchStart) && isFight) {
            if (pArm->GetPunchKind() == 0) {
                frame.flags |= TAIL_START_FLAGS[i][0];
            } else if (pArm->GetPunchKind() == 4 ||
                       pArm->GetPunchKind() == 3 ||
                       pArm->GetPunchKind() == 1 ||
                       pArm->GetPunchKind() == 2) {
                frame.flags |= TAIL_START_FLAGS[i][1];
            }
        }

        if (pArm->IsState(RPBoxArm::EIs_Punch)) {
            int se = SWING_SES[pArm->GetPunchKind()];
            if (pArm->mPunch.mFlags & RPBoxPunch::EFlag_7) {
                se = 4;
            }
            RPBoxScene::GetInstance()->GetSound()->HoldSwing(
                mpBoxer->mSlot, i, se, mpBoxer->IsTraining(),
                Clamp(pArm->mPunch.mPower));

            if (isFight) {
                if (pArm->GetPunchKind() == 0) {
                    frame.flags |= TAIL_FLAGS[i][0];
                } else if (pArm->GetPunchKind() == 4 ||
                           pArm->GetPunchKind() == 3 ||
                           pArm->GetPunchKind() == 1 ||
                           pArm->GetPunchKind() == 2) {
                    frame.flags |= TAIL_FLAGS[i][1];
                }
            }
        }

        int hit = EHit_None;
        if (pArm->IsFlag2(RPBoxArm::EFlag2_Result)) {
            int strength = pArm->mPunch.unk114;
            f32 power = pArm->mPunch.mPower * pArm->mPunch.mHitPower;

            switch (pArm->mPunch.mResult) {
            case RPBoxPunch::EResult_Head:
            case RPBoxPunch::EResult_Body:
                if (mpBoxer->mpOpponent != NULL &&
                    mpBoxer->mpOpponent->mNo == 2) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, 8, power);
                } else {
                    int se = 1;
                    if (strength == 4) {
                        se = 4;
                    } else if (pArm->mPunch.mResult ==
                               RPBoxPunch::EResult_Body) {
                        se = 5;
                    } else if (strength == 2) {
                        se = 2;
                    } else if (strength == 3) {
                        se = 3;
                    }
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, se, power);
                }
                break;

            case RPBoxPunch::EResult_Glove:
            case RPBoxPunch::EResult_Block:
                if (pArm->IsFlag2(RPBoxArm::EFlag2_Exhausted)) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, 0, power);
                    hit = EHit_Paling;
                } else {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, 0, power);
                    hit = EHit_Guard;
                }
                break;

            case RPBoxPunch::EResult_Sandbag: {
                BOOL isCrash = pArm->IsCrash();
                hit = EHit_Sandbag + isCrash;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, 9, power);
                if (isCrash) {
                    RPBoxScene::GetInstance()->GetSound()->PlayHit(
                        mpBoxer->mSlot, i, 10, power);
                }
                break;
            }

            case RPBoxPunch::EResult_7:
                mSe = 8;
                mSeTimer = 2;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, 6, power);
                break;

            case RPBoxPunch::EResult_8:
                mSe = 7;
                mSeTimer = 2;
                RPBoxScene::GetInstance()->GetSound()->PlayHit(
                    mpBoxer->mSlot, i, 7, power);
                break;
            }

            if (pArm->mPunch.mResult == RPBoxPunch::EResult_Head ||
                pArm->mPunch.mResult == RPBoxPunch::EResult_Body ||
                pArm->mPunch.mResult == RPBoxPunch::EResult_8) {
                hit = HIT_EFFECTS[strength];
            }
        }

        if (pArm->mFlags2 & RPBoxArm::EFlag2_MittHit) {
            hit = EHit_Mitt;
        }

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

    if ((mpBoxer->IsAction(13) || mpBoxer->IsAction(35)) &&
        mpBoxer->mView2D != -1) {
        frame.flags |= EFlag_DamageLine;
    }

    frame.sweatRatio = 1.0f - mpBoxer->mpCondition->mHealth;
    f32 down = mpBoxer->mpCondition->mDownRatio;
    frame.sweatPower = RPBoxLerp(0.6f, 1.0f - down, mpBoxer->mHitPower);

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
        if (pReplay->IsPlay() && !pReplay->IsFlag(RPBoxReplay::EFlag_Loop)) {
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

void RPBoxEffect::Reset() {
    mSeTimer = 0;
    mSe = 0;
    mpSweat->forceKill();

    if (mpBoxer->mNo != 2) {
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

    if (mpBoxer->mNo != 2) {
        for (int i = 0; i < RING_MAX; i++) {
            mpRings[i] = new RPBoxLifeRing();
            mpRings[i]->LoadResource(0, mpBoxer->mSlot != 0);
        }
    }

    mpReplay = new Frame[RPBoxReplay::FRAME_MAX];
}

RPBoxEffect::~RPBoxEffect() {}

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
