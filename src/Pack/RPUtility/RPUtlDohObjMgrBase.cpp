#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

s32 RP_DEBUG_STUB_7::sStepNum = 1;
f32 RP_DEBUG_STUB_7::sStepNumInv = 1.0f;
f32 RP_DEBUG_STUB_7::sFrameStep = 1.0f;
f32 RP_DEBUG_STUB_7::sFrameStepInv = 1.0f;

f32 RP_DEBUG_STUB_7::sFrame;
bool RP_DEBUG_STUB_7::sFrameTick;
RP_DEBUG_STUB_7* RP_DEBUG_STUB_7::spInstance;

RP_DEBUG_STUB_7::RP_DEBUG_STUB_7() : unk0(0), mModelNum(0) {
    spInstance = this;

    sStepNum = 1;
    sStepNumInv = 1.0f;
    sFrameStep = 1.0f;
    sFrameStepInv = sFrameStep / sStepNumInv;

    RP_DEBUG_STUB_6::spTail = NULL;
    RP_DEBUG_STUB_6::spHead = NULL;
    RP_DEBUG_STUB_6::ClearActive();
}

/**
 * @brief Hook of the derived class: creates the objects
 */
void RP_DEBUG_STUB_7::CreateObjects() {
    // Does nothing here
}

/**
 * @brief Creates the objects, then lets each one create its parts
 */
void RP_DEBUG_STUB_7::Create() {
    CreateObjects();

    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->VF_0xC();
    }
}

/**
 * @brief Lets every object load its resources
 */
void RP_DEBUG_STUB_7::LoadResource() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->VF_0x10();
    }
}

/**
 * @brief Hook of the derived class: activates the objects that the game mode
 * needs
 */
void RP_DEBUG_STUB_7::ActivateObjects() {
    // Does nothing here
}

/**
 * @brief Selects the active objects again, resets them and restarts the frame
 * counter
 */
void RP_DEBUG_STUB_7::Reset() {
    RP_DEBUG_STUB_6::ClearActive();
    ActivateObjects();

    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x14();
    }

    mModelNum = 0;
    sFrame = 0.0f;
    sFrameTick = false;
}

void RP_DEBUG_STUB_7::ClearModels() {
    mModelNum = 0;
}

/**
 * @brief Advances the frame counter and updates the active objects
 */
void RP_DEBUG_STUB_7::Calc() {
    s32 prev = sFrame;
    sFrame += sFrameStep;
    sFrameTick = prev < static_cast<s32>(sFrame);

    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x18();
    }
}

/**
 * @brief Updates the physics of the active objects
 * @details It runs once per frame. The physics steps are in RPBoxObjManager.
 */
void RP_DEBUG_STUB_7::CalcPhysics() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x1C();
    }
}

/**
 * @brief Enters the models of this frame into the scene
 */
void RP_DEBUG_STUB_7::Entry() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x20();
    }

    for (int i = 0; i < mModelNum; i++) {
        mpModels[i]->Entry();
    }
}

/**
 * @brief Lets every object clean up and empties the lists
 */
void RP_DEBUG_STUB_7::Exit() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->VF_0x24();
    }

    RP_DEBUG_STUB_6::spTail = NULL;
    RP_DEBUG_STUB_6::spHead = NULL;
    RP_DEBUG_STUB_6::ClearActive();
    spInstance = NULL;
}

/**
 * @brief Hook of the derived class: called in every drawing pass
 */
void RP_DEBUG_STUB_7::Draw() {
    // Does nothing here
}
