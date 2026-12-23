#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

// TODO: These belong to other units that have no header yet.
extern "C" {
const RPGolVec3& fn_80292294(RPGolFieldManager* pManager); // cup position
BOOL fn_8028ED9C();
}

RPGolBallManager* RPGolBallManager::spInstance;

static inline BOOL UpdateMax(f32* pMax, f32 value) {
    if (value > *pMax) {
        *pMax = value;
        return TRUE;
    }
    return FALSE;
}

void RPGolBallManager::CreateInstance() {
    spInstance = new RPGolBallManager();
}

void RPGolBallManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolBallManager::RPGolBallManager() {
    RPGolBall::InitTables();
    RPGolBall::CreateSimBalls();
    mpBalloons = new RPGolBalloon[4];
}

RPGolBallManager::~RPGolBallManager() {}

void RPGolBallManager::LoadResource() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].LoadResource(i);
    }
    for (int i = 0; i < RPGolPlayerManager::GetInstance()->GetPlayerNum();
         i++) {
        mpBalloons[i].LoadResource(i);
    }
}

void RPGolBallManager::Reset() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].Reset();
    }
    mpCurrentBall = mBalls;
}

void RPGolBallManager::SetupShot() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].HideTee();
    }

    mpCurrentBall =
        &mBalls[RPGolPlayerManager::GetInstance()->GetCurrentIndex()];
    mpCurrentBall->SetupShot();

    for (int i = 0; i < 4; i++) {
        mpBalloons[i].fn_802B02F8();
        mpBalloons[i].fn_802B02A8(FALSE);
    }
}

void RPGolBallManager::CalcModel() {
    int num = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    const RPGolVec3& rCamera =
        RPGolCameraManager::GetInstance()->GetCurrent()->GetPos();

    int orders[4];
    f32 dists[4];
    for (int i = 0; i < num; i++) {
        dists[i] =
            nw4r::math::VEC3DistSq(&rCamera, &mpBalloons[i].GetPos());
    }

    // Sort the balloons, the farthest one first
    for (int i = 0; i < num; i++) {
        f32 max = -1.0f;
        int idx = -1;
        for (int j = 0; j < num; j++) {
            f32 dist = dists[j];
            if (dist != -1.0f && UpdateMax(&max, dist)) {
                idx = j;
            }
        }
        orders[idx] = i;
        dists[idx] = -1.0f;
    }

    for (int i = 0; i < num; i++) {
        if (RPGolPlayerManager::GetInstance()->IsBallVisible(i)) {
            mBalls[i].CalcModel(
                i != RPGolPlayerManager::GetInstance()->GetCurrentIndex() &&
                mBalls[i].IsOnGreen());
            if (i != RPGolPlayerManager::GetInstance()->GetCurrentIndex()) {
                mpBalloons[i].SetDrawOrder(orders[i]);
                mpBalloons[i].fn_802B03B8(&mBalls[i]);
            }
        }
    }
}

void RPGolBallManager::SubCalc(BOOL) {
    if (mpCurrentBall->mIsMoving && mpCurrentBall->mpSwing == NULL) {
        mpCurrentBall->Step(FALSE);
    }
}

void RPGolBallManager::Calc() {
    if (mpCurrentBall->mIsMoving) {
        if (mpCurrentBall->mpSwing != NULL) {
            mpCurrentBall->CalcSwing();
        } else {
            mpCurrentBall->CalcPredict();
        }
    } else if (!mpCurrentBall->mIsReady && mpCurrentBall->unkB8) {
        mpCurrentBall->fn_802973DC();
    }

    mpCurrentBall->CalcSound();
    mpCurrentBall->CalcEffect();

    if (!fn_8028ED9C()) {
        BOOL near =
            nw4r::math::VEC3DistSq(
                &mpCurrentBall->GetPos(),
                &fn_80292294(RPGolFieldManager::GetInstance())) < 10000.0f;
        for (int i = 0; i < 4; i++) {
            mpBalloons[i].fn_802B02A8(mBalls[i].IsOnGreen() && near);
        }
    }
}

void RPGolBallManager::DrawShadow() {
    int num = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    for (int i = 0; i < num; i++) {
        if (RPGolPlayerManager::GetInstance()->IsBallVisible(i)) {
            BOOL marker =
                i != RPGolPlayerManager::GetInstance()->GetCurrentIndex() &&
                mBalls[i].IsOnGreen();
            if (!marker) {
                mBalls[i].DrawShadow();
            }
        }
    }
}

void RPGolBallManager::HideBalloons() {
    for (int i = 0; i < 4; i++) {
        mpBalloons[i].fn_802B02A8(FALSE);
    }
}

void RPGolBallManager::fn_8029B240() {
    for (int i = 0; i < 4; i++) {
        mpBalloons[i].fn_802B020C();
    }
}
