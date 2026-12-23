#ifndef RP_UTILITY_DEBUG_STUB_7_H
#define RP_UTILITY_DEBUG_STUB_7_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. Names are placeholders.

/**
 * @brief Release-stubbed manager that drives every RP_DEBUG_STUB_6 object
 * @details The Boxing scene creates it. Most hooks forward to the objects in
 * the all-objects list or the active list. It also keeps a frame counter and
 * a list of models to enter each frame.
 */
class RP_DEBUG_STUB_7 {
private:
    static const int MODEL_MAX = 256;

    u32 unk0;                           // at 0x0
    u16 mModelNum;                      // at 0x4
    RPGrpModel* mpModels[MODEL_MAX];    // at 0x8

public:
    RP_DEBUG_STUB_7();
    virtual ~RP_DEBUG_STUB_7() {} // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void Reset();   // at 0x14
    virtual void ClearModels(); // at 0x18
    virtual void Calc();    // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void Entry();   // at 0x24
    virtual void Exit();    // at 0x28
    virtual void VF_0x2C(); // at 0x2C
    virtual void VF_0x30(); // at 0x30
    virtual void VF_0x34(); // at 0x34

    /**
     * @brief Number of steps the owner splits each frame into (guess)
     */
    static s32 GetStepNum() {
        return sUnk0;
    }
    static void SetStepNum(s32 num) {
        sUnk0 = num;
        sUnk1 = 1.0f / num;
    }

    /**
     * @brief Game frames that pass per real frame; below one in slow motion
     */
    static f32 GetFrameStep() {
        return sFrameStep;
    }
    static void SetFrameStep(f32 step) {
        sFrameStep = step;
        sUnk2 = step > 1e-22f ? 1.0f / sFrameStep : 1e22f;
    }

    /**
     * @brief Gets the length of one simulation step, in frames
     */
    static f32 GetStep() {
        return sUnk1 * sFrameStep;
    }

    static RP_DEBUG_STUB_7* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Adds a model to draw in this frame, same as AddModel
     * @details As a member it loads the instance only once (RPBoxSandbag).
     */
    void EntryModel(RPGrpModel* pModel) {
        mpModels[mModelNum++] = pModel;
    }

    /**
     * @brief Tests whether a whole frame passed in this update (guess)
     */
    static bool IsFrameTick() {
        return sFrameTick;
    }

    /**
     * @brief Adds a model to draw in this frame
     */
    static void AddModel(RPGrpModel* pModel) {
        spInstance->mpModels[spInstance->mModelNum++] = pModel;
    }

private:
    static s32 sUnk0;
    static f32 sUnk1;
    static f32 sFrameStep;
    static f32 sUnk2;

    static f32 sFrame;
    static bool sFrameTick;
    static RP_DEBUG_STUB_7* spInstance;
};

//! @}

#endif
