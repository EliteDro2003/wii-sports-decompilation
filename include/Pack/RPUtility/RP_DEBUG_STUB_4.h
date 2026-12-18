#ifndef RP_UTILITY_DEBUG_STUB_4_H
#define RP_UTILITY_DEBUG_STUB_4_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Names are placeholders.

/**
 * @brief Release-stubbed singleton used by the Bowling scene
 */
class RP_DEBUG_STUB_4 {
public:
    static void CreateInstance();
    static void DestroyInstance();

    static RP_DEBUG_STUB_4* GetInstance() {
        return spInstance;
    }

    RP_DEBUG_STUB_4() {}
    virtual ~RP_DEBUG_STUB_4(); // at 0x8

    void Init(void* pArg);
    void Set(s32 arg0, s32 arg1);
    void Update();

private:
    static RP_DEBUG_STUB_4* spInstance;
};

/**
 * @brief Object holding one pointer, used by the Baseball scene
 */
class RP_DEBUG_STUB_5 {
public:
    bool SetPointer(void* p);

private:
    u32 unk0;    // at 0x0
    void* mpPtr; // at 0x4
};

//! @}

#endif
