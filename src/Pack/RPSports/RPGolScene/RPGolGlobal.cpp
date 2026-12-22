#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>

const f32 RPGolGlobal::STEP_TIME = 0.25f;
const f32 RPGolGlobal::MAX_POWER = 1.25f;
const f32 RPGolGlobal::KCOL_DISTANCE = 0.01f;

RPGolGlobal* RPGolGlobal::spInstance;

void RPGolGlobal::CreateInstance() {
    spInstance = new RPGolGlobal();
}

void RPGolGlobal::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolGlobal::~RPGolGlobal() {}

void RPGolGlobal::LoadResource() {}
