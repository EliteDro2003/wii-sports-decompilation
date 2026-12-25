#ifndef RP_UTILITY_DOH_GRAPH_SUN_H
#define RP_UTILITY_DOH_GRAPH_SUN_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Sun with a lens flare for the fields of Baseball and Golf
 * @details Each entry belongs to one view and has its own two models. The sun
 * keeps the same size on the screen at any distance. The flare hangs in front
 * of the camera and gets stronger the more the camera looks at the sun. It
 * fades out when the sun leaves the screen. Objects in front of the sun do not
 * matter.
 *
 * The owner calls CreateModel once, sets the view ID of the entries it needs,
 * then calls Reset, and Calc and Draw every frame.
 */
class RPUtlDohGraphSun : public IRPGrpModelCallback {
public:
    /**
     * @brief Per-view sun state (all positions in EFB pixels)
     */
    struct Entry {
        s8 viewID;                  // at 0x0, -1: not used
        RPGrpModel* pSunModel;      // at 0x4
        RPGrpModel* pLensModel;     // at 0x8
        nw4r::math::VEC3 screenPos; // at 0xC, center of the sun
        nw4r::math::VEC2 screenMin; // at 0x18, viewport of the view
        nw4r::math::VEC2 screenMax; // at 0x20
        f32 visibility;             // at 0x28, 0 (off the screen) to 1
        bool centerVisible;         // at 0x2C
        f32 glare;                  // at 0x30, set but never read
        bool enable;                // at 0x34

        Entry() {}
    };

public:
    RPUtlDohGraphSun(u8 viewNum);
    virtual ~RPUtlDohGraphSun() {} // at 0x8

    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

    void CreateModel();
    void Reset();
    void Calc(const nw4r::math::VEC3& rPos);
    void Draw();
    void CalcVisibility();

    Entry& GetEntry(int idx) {
        return mpEntries[idx];
    }

    // NOTE: Names are guesses (RPGolFieldManager)
    void SetSunSize(f32 size) {
        mSunSize = size;
    }
    void SetLensScale(f32 scale) {
        mLensScale = scale;
    }
    void SetLensDepth(f32 scale, f32 min) {
        mLensDepthScale = scale;
        mLensDepthMin = min;
    }
    void SetConeScale(f32 scale) {
        mConeScale = scale;
    }

private:
    // "Aim" is 1 when the camera looks straight at the sun, 0 at 90 degrees
    u8 mViewNum;            // at 0x4
    Entry* mpEntries;       // at 0x8
    nw4r::math::VEC3 mPos;  // at 0xC, position of the sun in the world
    f32 unk18;              // at 0x18, never used
    f32 mSunRadius;         // at 0x1C, radius of the sun model at scale 1
    f32 mSunSize;           // at 0x20, wanted radius on the screen (pixels)
    f32 mLensDistance;      // at 0x24, Z of the flare in front of the camera
    f32 mGlareStart;        // at 0x28, aim at which the flare appears
    f32 mLensStart;         // at 0x2C, aim at which the flare starts to grow
    f32 mGlareScale;        // at 0x30, scale of the flare alpha
    f32 mLensScaleMin;      // at 0x34, share of mLensScale below mLensStart
    f32 mLensScale;         // at 0x38, scale of the full flare
    f32 mLensDepthScale;    // at 0x3C, Z scale relative to mLensScale
    f32 mLensDepthMin;      // at 0x40, share of the Z scale below mLensStart
    f32 mSampleRadius;      // at 0x44, size of the visibility test (pixels)
    f32 mVisibilityRate;    // at 0x48, how fast the visibility changes
    u8 mSunAlpha;           // at 0x4C
    f32 mConeScale;         // at 0x50, scale of the joint "cone2" of the sun
};

//! @}

#endif
