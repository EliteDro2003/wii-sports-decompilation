#include <Pack/RPSports/RPTnsScene/RPTnsCameraSelect.h>

static const nw4r::math::VEC3 sPos(8.0f, 380.0f, 0.0f);

RPTnsCameraSelect::RPTnsCameraSelect() {}

/**
 * @brief Sets the view. The court lies on its side: the left of the screen is
 * positive Z
 */
void RPTnsCameraSelect::OnReset() {
    mPos = sPos;

    mDir.z = RPUtlDirMath::VEC3_Y;
    mDir.y.x = -1.0f;
    mDir.y.y = mDir.y.z = 0.0f;
    mDir.x.z = -1.0f;
    mDir.x.x = mDir.x.y = 0.0f;

    mFovy = 30.0f;
}

void RPTnsCameraSelect::OnEnter() {}

void RPTnsCameraSelect::Calc() {}

void RPTnsCameraSelect::OnCalcView() {}
