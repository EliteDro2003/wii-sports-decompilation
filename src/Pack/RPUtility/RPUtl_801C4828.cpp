#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RP_DEBUG_STUB_4* RP_DEBUG_STUB_4::spInstance = NULL;

bool RP_DEBUG_STUB_5::SetPointer(void* p) {
    mpPtr = p;
    return true;
}

void RP_DEBUG_STUB_4::CreateInstance() {
    spInstance = new RP_DEBUG_STUB_4();
}

void RP_DEBUG_STUB_4::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RP_DEBUG_STUB_4::~RP_DEBUG_STUB_4() {}

void RP_DEBUG_STUB_4::Update() {
    // Stubbed for release
}

void RP_DEBUG_STUB_4::Set(s32 /* arg0 */, s32 /* arg1 */) {
    // Stubbed for release
}

void RP_DEBUG_STUB_4::Init(void* /* pArg */) {
    // Stubbed for release
}
