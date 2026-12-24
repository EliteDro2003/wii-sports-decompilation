#include <Pack/RPSports/RPTnsScene/RPTnsAccAnalyzer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsAccAnalyzerServe.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>

#include <egg/core.h>

#include <nw4r/math.h>

#include <cmath>

/**
 * @brief Makes the remote of the player rumble
 */
inline void RPTnsCtrlPlayer::Rumble() {
    EGG::CoreControllerMgr::instance()
        ->getNthController(mpPlayer->mpData->mChannel)
        ->startPowerFrameRumble(1.0f, 8, false);
}

/**
 * @brief Sets the spin, also for the ball if this player hit it last
 */
inline void RPTnsCtrlPlayer::SetSpin(RPTnsBall* pBall, f32 spin) {
    if (pBall->mpPlayer == mpPlayer) {
        pBall->SetSpin(spin);
        mpPlayer->UpdateBallPath(pBall);
    }
    mSpin = spin;
}

/**
 * @brief Destructor
 */
RPTnsCtrlPlayer::~RPTnsCtrlPlayer() {}

/**
 * @brief Constructor
 */
RPTnsCtrlPlayer::RPTnsCtrlPlayer() {
    mpAnalyzer = new RPTnsAccAnalyzer(this);
    mpAnalyzerServe = new RPTnsAccAnalyzerServe();
}

void RPTnsCtrlPlayer::Reset() {
    mpBall = NULL;
    mTossTime = 0;
    mPower = 0.0f;
    mSpin = 0.0f;
}

void RPTnsCtrlPlayer::PreCalc() {
    if (RPTnsMain::GetInstance()->GetReplay()->GetState() ==
        RPUtlMotionRecorder::STATE_PLAY) {
        return;
    }

    int bias;
    if (mpPlayer->mState == RPTnsPlayer::EState_None) {
        bias = RPTnsAccAnalyzer::ESide_None;
    } else if (mpPlayer->mState == RPTnsPlayer::EState_Serve) {
        if (mpPlayer->mpData->mHand != 0) {
            bias = RPTnsAccAnalyzer::ESide_Left;
        } else {
            bias = RPTnsAccAnalyzer::ESide_Right;
        }
    } else {
        bias = mpPlayer->mSide;
    }

    mpAnalyzer->Calc(mpPlayer->mpData->mChannel, bias);
    mpAnalyzerServe->Calc(mpPlayer->mpData->mChannel);

    mPower = nw4r::math::FSqrt(mpAnalyzer->GetPower());
    if (mPower > 1.0f) {
        mPower = 1.0f;
    } else if (mPower < 0.0f) {
        mPower = 0.0f;
    }

    // Not used
    f32 power = nw4r::math::FSqrt(mpAnalyzer->GetPower());

    mpPlayer->mpSwing->mRemotePitch = std::asin(-mpAnalyzer->GetRatioZ());

    if (mTossTime > 0.0f) {
        mTossTime--;
    }

    if (mpPlayer->mState != RPTnsPlayer::EState_Serve) {
        return;
    }

    BOOL isToss = FALSE;
    if (EGG::CoreControllerMgr::instance()
            ->getNthController(mpPlayer->mpData->mChannel)
            ->downTrigger(EGG::cCORE_BUTTON_A)) {
        isToss = TRUE;
    }

    if (mpAnalyzerServe->IsTossStart()) {
        isToss = TRUE;

        // Not used
        f32 tossPower = mpAnalyzerServe->GetPower();
        if (tossPower > 1.0f) {
            tossPower = 1.0f;
        }
        if (tossPower < 0.0f) {
            tossPower = 0.0f;
        }
    }

    if (isToss && mpPlayer->Toss(1.0f)) {
        mTossTime = 20;
    }
}

void RPTnsCtrlPlayer::Calc() {}

void RPTnsCtrlPlayer::OnSwingStart() {
    mpBall = NULL;
    mSpin = 0.0f;
}

void RPTnsCtrlPlayer::OnSwingSide(int side) {
    if (mpPlayer->mState == RPTnsPlayer::EState_Serve) {
        if (mpPlayer->mpTossBall != NULL && mTossTime == 0 &&
            mpPlayer->mpSwing->mState == RPTnsSwing::EState_None) {
            mpPlayer->Swing(RPTnsSwing::EState_Serve);
        }
        return;
    }

    if (side == mpPlayer->mpSwing->mState) {
        return;
    }

    if (RPTnsConfig::GetInstance()->mIsSwingAssist) {
        // Use the swing that hits the ball, whatever the remote did
        if (side == RPTnsSwing::EState_Forehand) {
            if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Forehand, NULL,
                                            NULL, NULL, 0)) {
                mpPlayer->Swing(RPTnsSwing::EState_Forehand);
            } else if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Backhand,
                                                   NULL, NULL, NULL, 0)) {
                mpPlayer->Swing(RPTnsSwing::EState_Backhand);
            } else {
                RPTnsBall* pBall = mpPlayer->GetBall();
                if (pBall == NULL) {
                    mpPlayer->Swing(RPTnsSwing::EState_Forehand);
                } else {
                    nw4r::math::VEC3 pos;
                    pBall->Predict(5, &pos, NULL);
                    mpPlayer->Mirror(&pos, &pos);
                    if (pos.x - mpPlayer->GetPos()->x >= 0.0f) {
                        mpPlayer->Swing(RPTnsSwing::EState_Forehand);
                    } else {
                        mpPlayer->Swing(RPTnsSwing::EState_Backhand);
                    }
                }
            }
        } else {
            if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Backhand, NULL,
                                            NULL, NULL, 0)) {
                mpPlayer->Swing(RPTnsSwing::EState_Backhand);
            } else if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Forehand,
                                                   NULL, NULL, NULL, 0)) {
                mpPlayer->Swing(RPTnsSwing::EState_Forehand);
            } else {
                RPTnsBall* pBall = mpPlayer->GetBall();
                if (pBall == NULL) {
                    mpPlayer->Swing(RPTnsSwing::EState_Backhand);
                } else {
                    nw4r::math::VEC3 pos;
                    pBall->Predict(5, &pos, NULL);
                    mpPlayer->Mirror(&pos, &pos);
                    if (pos.x - mpPlayer->GetPos()->x >= 0.0f) {
                        mpPlayer->Swing(RPTnsSwing::EState_Forehand);
                    } else {
                        mpPlayer->Swing(RPTnsSwing::EState_Backhand);
                    }
                }
            }
        }
    } else if (side == RPTnsSwing::EState_Forehand) {
        mpPlayer->Swing(RPTnsSwing::EState_Forehand);
    } else {
        mpPlayer->Swing(RPTnsSwing::EState_Backhand);
    }
}

void RPTnsCtrlPlayer::OnSwingEnd() {
    RPTnsBall* pBall = mpBall;
    if (pBall == NULL) {
        return;
    }

    const RPTnsPlayer* pPlayer = mpPlayer;
    if (RPTnsConfig::GetInstance()->mIsSwingAssist) {
        SetSpin(pBall, 0.0f);
        return;
    }

    mpBall = NULL;

    f32 range = mpAnalyzer->GetAngleRange();
    if (range > 0.0f && range < 1.7f && mpAnalyzer->GetTurn() / range > 3.0f) {
        f32 t = (1.7f - range) / 0.5f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        SetSpin(pBall, -t * pPlayer->mAbility.spinMin);
    } else if (range > 3.14f) {
        f32 t = (range - 3.14f) / (5.0f - 3.14f);
        if (t > 1.0f) {
            t = 1.0f;
        }
        SetSpin(pBall, t * pPlayer->mAbility.spinMax);
    } else {
        SetSpin(pBall, 0.0f);
    }
}

void RPTnsCtrlPlayer::OnServe(RPTnsBall* pBall) {
    RPTnsCtrl::OnServe(pBall);
    Rumble();
}

void RPTnsCtrlPlayer::OnHit(RPTnsBall* pBall) {
    f32 power = (mpAnalyzer->GetPower() - 0.4f) / (1.1f - 0.4f);
    if (power > 1.0f) {
        power = 1.0f;
    } else if (power < 0.0f) {
        power = 0.0f;
    }

    nw4r::math::VEC3 dir;
    f32 pitch = mpPlayer->mpSwing->mHitPitch;
    CalcShotDir(&dir, mpPlayer->mpSwing->mAngle, pitch,
                mpPlayer->mpSwing->mState, &pBall->mPos);

    f32 height = (mpAnalyzer->GetTiltZ() - -0.3f) / (0.8f - -0.3f);
    if (height > 1.0f) {
        height = 1.0f;
    } else if (height < 0.0f) {
        height = 0.0f;
    }

    Shot(pBall, &dir, power, height);
    pBall->SetSpin(mSpin);
    Rumble();
}

void RPTnsCtrlPlayer::OnSwing(RPTnsBall* pBall) {
    // NOTE: MWCC merges the two tests into one if both are written with ==
    if (!mpPlayer->mpSwing->mState || mpPlayer->mpSwing->mState == RPTnsSwing::EState_Backhand) {
        mpBall = pBall;
    } else {
        mpBall = NULL;
    }

    mpAnalyzer->Lock();
}

void RPTnsCtrlPlayer::OnEnemyShot() {
    mpBall = NULL;
}
