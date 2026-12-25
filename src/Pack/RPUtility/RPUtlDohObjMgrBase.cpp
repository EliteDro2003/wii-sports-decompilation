#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

s32 RPUtlDohObjMgrBase::sStepNum = 1;
f32 RPUtlDohObjMgrBase::sStepNumInv = 1.0f;
f32 RPUtlDohObjMgrBase::sFrameStep = 1.0f;
f32 RPUtlDohObjMgrBase::sFrameStepInv = 1.0f;

f32 RPUtlDohObjMgrBase::sFrame;
bool RPUtlDohObjMgrBase::sFrameTick;
RPUtlDohObjMgrBase* RPUtlDohObjMgrBase::spInstance;

RPUtlDohObjMgrBase::RPUtlDohObjMgrBase() : unk0(0), mModelNum(0) {
    spInstance = this;

    sStepNum = 1;
    sStepNumInv = 1.0f;
    sFrameStep = 1.0f;
    sFrameStepInv = sFrameStep / sStepNumInv;

    RPUtlDohObjBase::spTail = NULL;
    RPUtlDohObjBase::spHead = NULL;
    RPUtlDohObjBase::ClearActive();
}

/**
 * @brief Hook of the derived class: creates the objects
 */
void RPUtlDohObjMgrBase::CreateObjects() {
    // Does nothing here
}

/**
 * @brief Creates the objects, then lets each one create its parts
 */
void RPUtlDohObjMgrBase::Create() {
    CreateObjects();

    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->Create();
    }
}

/**
 * @brief Lets every object load its resources
 */
void RPUtlDohObjMgrBase::LoadResource() {
    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->LoadResource();
    }
}

/**
 * @brief Hook of the derived class: activates the objects that the game mode
 * needs
 */
void RPUtlDohObjMgrBase::ActivateObjects() {
    // Does nothing here
}

/**
 * @brief Selects the active objects again, resets them and restarts the frame
 * counter
 */
void RPUtlDohObjMgrBase::Reset() {
    RPUtlDohObjBase::ClearActive();
    ActivateObjects();

    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->Reset();
    }

    mModelNum = 0;
    sFrame = 0.0f;
    sFrameTick = false;
}

void RPUtlDohObjMgrBase::ClearModels() {
    mModelNum = 0;
}

/**
 * @brief Advances the frame counter and updates the active objects
 */
void RPUtlDohObjMgrBase::Calc() {
    s32 prev = sFrame;
    sFrame += sFrameStep;
    sFrameTick = prev < static_cast<s32>(sFrame);

    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->Calc();
    }
}

/**
 * @brief Updates the physics of the active objects
 * @details It runs once per frame. The physics steps are in RPBoxObjManager.
 */
void RPUtlDohObjMgrBase::CalcPhysics() {
    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->CalcPhysics();
    }
}

/**
 * @brief Enters the models of this frame into the scene
 */
void RPUtlDohObjMgrBase::Entry() {
    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->Entry();
    }

    for (int i = 0; i < mModelNum; i++) {
        mpModels[i]->Entry();
    }
}

/**
 * @brief Lets every object clean up and empties the lists
 */
void RPUtlDohObjMgrBase::Exit() {
    for (RPUtlDohObjBase* pIt = RPUtlDohObjBase::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->Exit();
    }

    RPUtlDohObjBase::spTail = NULL;
    RPUtlDohObjBase::spHead = NULL;
    RPUtlDohObjBase::ClearActive();
    spInstance = NULL;
}

/**
 * @brief Hook of the derived class: called in every drawing pass
 */
void RPUtlDohObjMgrBase::Draw() {
    // Does nothing here
}
