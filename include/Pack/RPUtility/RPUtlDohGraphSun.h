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
 * @brief Sun billboard with a lens flare, drawn once per view
 */
class RPUtlDohGraphSun : public IRPGrpModelCallback {
public:
    /**
     * @brief Per-view sun state
     */
    struct Entry {
        s8 viewID;                   // at 0x0
        RPGrpModel* pSunModel;       // at 0x4
        RPGrpModel* pLensModel;      // at 0x8
        nw4r::math::VEC3 screenPos;  // at 0xC
        nw4r::math::VEC2 screenMin;  // at 0x18
        nw4r::math::VEC2 screenMax;  // at 0x20
        f32 visibility;              // at 0x28
        bool centerVisible;          // at 0x2C
        f32 glare;                   // at 0x30
        bool enable;                 // at 0x34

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
    u8 mViewNum;                 // at 0x4
    Entry* mpEntries;            // at 0x8
    nw4r::math::VEC3 mPos;       // at 0xC
    f32 unk18;                   // at 0x18
    f32 mSunRadius;              // at 0x1C
    f32 mSunSize;                // at 0x20
    f32 mLensDistance;           // at 0x24
    f32 mGlareStart;             // at 0x28
    f32 mLensStart;              // at 0x2C
    f32 mGlareScale;             // at 0x30
    f32 mLensScaleMin;           // at 0x34
    f32 mLensScale;              // at 0x38
    f32 mLensDepthScale;         // at 0x3C
    f32 mLensDepthMin;           // at 0x40
    f32 mSampleRadius;           // at 0x44
    f32 mVisibilityRate;         // at 0x48
    u8 mSunAlpha;                // at 0x4C
    f32 mConeScale;              // at 0x50
};

//! @}

#endif
