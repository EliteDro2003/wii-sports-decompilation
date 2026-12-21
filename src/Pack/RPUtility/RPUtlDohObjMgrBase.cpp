#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

s32 RP_DEBUG_STUB_7::sUnk0 = 1;
f32 RP_DEBUG_STUB_7::sUnk1 = 1.0f;
f32 RP_DEBUG_STUB_7::sFrameStep = 1.0f;
f32 RP_DEBUG_STUB_7::sUnk2 = 1.0f;

f32 RP_DEBUG_STUB_7::sFrame;
bool RP_DEBUG_STUB_7::sFrameTick;
RP_DEBUG_STUB_7* RP_DEBUG_STUB_7::spInstance;

RP_DEBUG_STUB_7::~RP_DEBUG_STUB_7() {}

RP_DEBUG_STUB_7::RP_DEBUG_STUB_7() : unk0(0), mModelNum(0) {
    spInstance = this;

    sUnk0 = 1;
    sUnk1 = 1.0f;
    sFrameStep = 1.0f;
    sUnk2 = sFrameStep / sUnk1;

    RP_DEBUG_STUB_6::spTail = NULL;
    RP_DEBUG_STUB_6::spHead = NULL;
    RP_DEBUG_STUB_6::ClearActive();
}

void RP_DEBUG_STUB_7::VF_0x2C() {
    // Stubbed for release
}

void RP_DEBUG_STUB_7::VF_0xC() {
    VF_0x2C();

    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->VF_0xC();
    }
}

void RP_DEBUG_STUB_7::VF_0x10() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spHead; pIt != NULL;
         pIt = pIt->mpNext) {
        pIt->VF_0x10();
    }
}

void RP_DEBUG_STUB_7::VF_0x30() {
    // Stubbed for release
}

void RP_DEBUG_STUB_7::Reset() {
    RP_DEBUG_STUB_6::ClearActive();
    VF_0x30();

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

void RP_DEBUG_STUB_7::Calc() {
    s32 prev = sFrame;
    sFrame += sFrameStep;
    sFrameTick = prev < static_cast<s32>(sFrame);

    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x18();
    }
}

void RP_DEBUG_STUB_7::VF_0x20() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x1C();
    }
}

void RP_DEBUG_STUB_7::Entry() {
    for (RP_DEBUG_STUB_6* pIt = RP_DEBUG_STUB_6::spActiveHead; pIt != NULL;
         pIt = pIt->mpNextActive) {
        pIt->VF_0x20();
    }

    for (int i = 0; i < mModelNum; i++) {
        mpModels[i]->Entry();
    }
}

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

void RP_DEBUG_STUB_7::VF_0x34() {
    // Stubbed for release
}
