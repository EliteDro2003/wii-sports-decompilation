#ifndef RP_GRAPHICS_MODEL_MATERIAL_H
#define RP_GRAPHICS_MODEL_MATERIAL_H
#include <Pack/types_pack.h>

#include <nw4r/g3d.h>

#include <revolution/GX.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpModel;

/**
 * @brief Settings of one material of a model, which the game can change
 *
 * RPGrpModel creates one for each of its materials. The constructor copies the
 * settings out of the material resource. To change a material, the game changes
 * the copy and sets the matching flag with SetSyncFlags. Calc then writes the
 * flagged settings back, before the model is drawn.
 *
 * The resource is shared by all models that are made from it, except for the
 * parts that the model has its own copy of (bufferOption in
 * RPGrpModel::Construct).
 */
class RPGrpModelMaterial {
public:
    /**
     * @brief Settings to write back to the material resource
     */
    enum ESyncFlag {
        ESyncFlag_ResGenMode = 1 << 0,   //!< GenMode
        ESyncFlag_ResMatChan = 1 << 1,   //!< ChanCtrl
        ESyncFlag_ResMatPix = 1 << 3,    //!< MatPix
        ESyncFlag_ResMatTev = 1 << 4,    //!< MatTevColor
        ESyncFlag_ResTexSrt = 1 << 9,    //!< Texture effect matrices
        ESyncFlag_ChanColor = 1 << 11,   //!< ChanColor
        ESyncFlag_TevSwapMode = 1 << 12, //!< TevSwapMode
    };

    /**
     * @brief TEV color registers, an index for MatTevColor::colors
     */
    enum ETevColor {
        ETevColor_Reg0,
        ETevColor_Reg1,
        ETevColor_Reg2,

        ETevColor_Max
    };

    /**
     * @brief TEV constant colors, an index for MatTevColor::kColors
     */
    enum ETevKColor {
        ETevKColor_Reg0,
        ETevKColor_Reg1,
        ETevKColor_Reg2,
        ETevKColor_Reg3,

        ETevKColor_Max
    };

    /**
     * @brief General settings
     */
    struct GenMode {
        u8 numChans;     // at 0x0
        u8 numTexGens;   // at 0x1
        u8 numTevStages; // at 0x2
        u8 numIndStages; // at 0x3
        u8 cullMode;     // at 0x4
    };

    /**
     * @brief Color channel control settings
     */
    struct ChanCtrl {
        bool enable;  // at 0x0
        u8 lightMask; // at 0x1
        u8 ambSrc;    // at 0x2
        u8 matSrc;    // at 0x3
        u8 diffuseFn; // at 0x4
        u8 attnFn;    // at 0x5
        u8 PADDING_0x6[0x8 - 0x6];
    };

    /**
     * @brief Color channel colors
     */
    struct ChanColor {
        GXColor ambColor; // at 0x0
        GXColor matColor; // at 0x4
    };

    /**
     * @brief Pixel settings
     */
    struct MatPix {
        u8 alphaComp0;       // at 0x0
        u8 alphaComp1;       // at 0x1
        u8 alphaRef0;        // at 0x2
        u8 alphaRef1;        // at 0x3
        u8 alphaOp;          // at 0x4
        bool zCompare;       // at 0x5
        bool zUpdate;        // at 0x6
        u8 zFunc;            // at 0x7
        u8 blendMode;        // at 0x8
        u8 blendSrcFactor;   // at 0x9
        u8 blendDstFactor;   // at 0xA
        u8 blendLogicOp;     // at 0xB
        bool dstAlphaEnable; // at 0xC
        u8 dstAlpha;         // at 0xD
        u8 PADDING_0xE[0x10 - 0xE];
    };

    /**
     * @brief TEV swap mode table
     */
    struct TevSwapMode {
        u8 r; // at 0x0
        u8 g; // at 0x1
        u8 b; // at 0x2
        u8 a; // at 0x3
    };

    /**
     * @brief TEV color settings
     */
    struct MatTevColor {
        GXColor kColors[ETevKColor_Max];  // at 0x0
        GXColorS10 colors[ETevColor_Max]; // at 0x10

        void SetTevColor(int idx, const GXColor& rColor) {
            colors[idx].r = rColor.r;
            colors[idx].g = rColor.g;
            colors[idx].b = rColor.b;
            colors[idx].a = rColor.a;
        }
        void SetTevColor(int idx, u8 r, u8 g, u8 b, u8 a) {
            colors[idx].r = r;
            colors[idx].g = g;
            colors[idx].b = b;
            colors[idx].a = a;
        }
        void SetTevColor(int idx, u8 r, u8 g, u8 b) {
            colors[idx].r = r;
            colors[idx].g = g;
            colors[idx].b = b;
        }
        void SetTevColorAlpha(ETevColor idx, u8 alpha) {
            colors[idx].a = alpha;
        }

        void SetTevKColor(int idx, u8 r, u8 g, u8 b) {
            kColors[idx].r = r;
            kColors[idx].g = g;
            kColors[idx].b = b;
        }
        void SetTevKColor(int idx, const GXColor& rColor) {
            kColors[idx] = rColor;
        }
    };

private:
    /**
     * @brief Material flags
     */
    enum EFlag {
        //! Material should be drawn. Set by the constructor, never cleared.
        EFlag_Visible = 1 << 0,
        //! Visibility in the material resource
        EFlag_PrevVisible = 1 << 1,
    };

    //! Number of color channels, each with a color and an alpha part
    static const int CHAN_NUM = 2;
    //! Number of channel controls (color 0, color 1, alpha 0 and alpha 1)
    static const int CHAN_CTRL_NUM = GX_ALPHA1 - GX_COLOR0 + 1;

    //! Pixel settings used when the material resource has none
    static const MatPix DEFAULT_MAT_PIX;

private:
    //! Settings to write back to the material resource (ESyncFlag bits)
    u32 mSyncFlags; // at 0x0

    u16 unk4; // set to 0, not read
    //! Material flags
    u8 mFlags; // at 0x6

    //! General settings
    GenMode mGenMode; // at 0x7
    char unkC[0x10 - 0xC]; // not used
    //! Color channel control settings, by GXChannelID
    ChanCtrl* mpChanCtrls[CHAN_CTRL_NUM]; // at 0x10
    //! TEV color settings
    MatTevColor mMatTevColor; // at 0x20
    //! Pixel settings
    MatPix mMatPix; // at 0x48
    //! Texture effect matrices. They lie in the material resource itself.
    nw4r::math::MTX34* mpEffectMtxs[GX_MAX_TEXMAP]; // at 0x58
    u8* unk78; // one byte per TEV stage, never written or read
    //! Color channel colors
    ChanColor* mpChanColors[CHAN_NUM]; // at 0x7C
    //! TEV swap mode tables
    TevSwapMode mTevSwapModes[GX_MAX_TEVSWAP]; // at 0x84
    char unk94[0x98 - 0x94]; // not used

    //! Material resource
    const nw4r::g3d::ResMat mResMat; // at 0x98
    //! Model instance's copy of the material resource
    nw4r::g3d::ScnMdl::CopiedMatAccess mCopiedMatAccess; // at 0x9C

public:
    RPGrpModelMaterial(RPGrpModel* pModel, u16 idx);

    virtual ~RPGrpModelMaterial() {} // at 0x8

    void Calc();

    void GetGenMode(GenMode* pGenMode);
    void SetGenMode(const GenMode& rGenMode);

    void SetManualMapMode(u32 id);

    void SetSyncFlags(u32 flags) {
        mSyncFlags |= flags;
    }

    /**
     * @brief Gets the effect matrix of a texture, for reading and writing
     *
     * After a change the caller sets ESyncFlag_ResTexSrt.
     */
    nw4r::math::MTX34* GetEffectMtx(int idx) const {
        return mpEffectMtxs[idx];
    }

    MatTevColor* GetMatTevColor() {
        return &mMatTevColor;
    }

    // NOTE: Name is a guess (RPGolModel).
    void SetZUpdate(bool update) {
        mMatPix.zUpdate = update;
        mSyncFlags |= ESyncFlag_ResMatPix;
    }

    u8 GetCullMode() const {
        return mGenMode.cullMode;
    }
    void SetCullMode(GXCullMode cullMode) {
        mGenMode.cullMode = cullMode;
    }

private:
    bool GetChanCtrl(u8 id, ChanCtrl* pChanCtrl);
    void SetChanCtrl(u8 id, const ChanCtrl& rChanCtrl);

    bool GetChanColor(u8 idx, ChanColor* pChanColor);
    void SetChanColor(u8 idx, const ChanColor& rChanColor);

    void GetMatPix(MatPix* pMatPix);
    void SetMatPix(const MatPix& rMatPix);

    void GetMatTevColor(MatTevColor* pMatTevColor);
    void SetMatTevColor(const MatTevColor& rMatTevColor);

    void GetTevSwapModes(TevSwapMode* pSwapModes);
    void SetTevSwapModes(const TevSwapMode* pSwapModes);

    void GetEffectMtxs(nw4r::math::MTX34** ppEffectMtxs);
    void SetEffectMtxs();

    // NOTE: Names below are guesses.

    /**
     * Material resource accessors
     *
     * These use the model instance's copy when there is one.
     */
#define RP_MATERIAL_RESOURCE_FUNC_DEF(TYPE, NAME)                              \
    nw4r::g3d::TYPE NAME() {                                                   \
        if (!mCopiedMatAccess.IsValid()) {                                     \
            return GetResMat().NAME();                                         \
        }                                                                      \
                                                                               \
        nw4r::g3d::TYPE copy = mCopiedMatAccess.NAME(false);                   \
                                                                               \
        if (copy.IsValid()) {                                                  \
            return copy;                                                       \
        }                                                                      \
                                                                               \
        return GetResMat().NAME();                                             \
    }

    RP_MATERIAL_RESOURCE_FUNC_DEF(ResGenMode, GetResGenMode);
    RP_MATERIAL_RESOURCE_FUNC_DEF(ResMatChan, GetResMatChan);
    RP_MATERIAL_RESOURCE_FUNC_DEF(ResMatPix, GetResMatPix);
    RP_MATERIAL_RESOURCE_FUNC_DEF(ResMatTevColor, GetResMatTevColor);
    RP_MATERIAL_RESOURCE_FUNC_DEF(ResTexSrt, GetResTexSrt);

#undef RP_MATERIAL_RESOURCE_FUNC_DEF

    nw4r::g3d::ResTev GetResTev() {
        if (!mCopiedMatAccess.IsValid()) {
            return mResMat.GetResTev();
        }

        nw4r::g3d::ResTev copy = mCopiedMatAccess.GetResTev(false);

        if (copy.IsValid()) {
            return copy;
        }

        return mResMat.GetResTev();
    }

    nw4r::g3d::ResMat& GetResMat() {
        return const_cast<nw4r::g3d::ResMat&>(mResMat);
    }

    /**
     * @brief Tests whether the material should be drawn
     */
    bool TestVisible() const {
        return mFlags & EFlag_Visible;
    }
    /**
     * @brief Tests whether the material resource is visible
     */
    bool TestPrevVisible() const {
        return mFlags & EFlag_PrevVisible;
    }
};

//! @}

#endif
