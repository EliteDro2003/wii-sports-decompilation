#include <revolution/GX.h>

#include <string.h>

// BP registers of each texture map
u8 GXTexMode0Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETMODE0_TEX0, GX_BP_REG_SETMODE0_TEX1, GX_BP_REG_SETMODE0_TEX2,
    GX_BP_REG_SETMODE0_TEX3, GX_BP_REG_SETMODE0_TEX4, GX_BP_REG_SETMODE0_TEX5,
    GX_BP_REG_SETMODE0_TEX6, GX_BP_REG_SETMODE0_TEX7};
u8 GXTexMode1Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETMODE1_TEX0, GX_BP_REG_SETMODE1_TEX1, GX_BP_REG_SETMODE1_TEX2,
    GX_BP_REG_SETMODE1_TEX3, GX_BP_REG_SETMODE1_TEX4, GX_BP_REG_SETMODE1_TEX5,
    GX_BP_REG_SETMODE1_TEX6, GX_BP_REG_SETMODE1_TEX7};
u8 GXTexImage0Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETIMAGE0_TEX0, GX_BP_REG_SETIMAGE0_TEX1,
    GX_BP_REG_SETIMAGE0_TEX2, GX_BP_REG_SETIMAGE0_TEX3,
    GX_BP_REG_SETIMAGE0_TEX4, GX_BP_REG_SETIMAGE0_TEX5,
    GX_BP_REG_SETIMAGE0_TEX6, GX_BP_REG_SETIMAGE0_TEX7};
u8 GXTexImage1Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETIMAGE1_TEX0, GX_BP_REG_SETIMAGE1_TEX1,
    GX_BP_REG_SETIMAGE1_TEX2, GX_BP_REG_SETIMAGE1_TEX3,
    GX_BP_REG_SETIMAGE1_TEX4, GX_BP_REG_SETIMAGE1_TEX5,
    GX_BP_REG_SETIMAGE1_TEX6, GX_BP_REG_SETIMAGE1_TEX7};
u8 GXTexImage2Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETIMAGE2_TEX0, GX_BP_REG_SETIMAGE2_TEX1,
    GX_BP_REG_SETIMAGE2_TEX2, GX_BP_REG_SETIMAGE2_TEX3,
    GX_BP_REG_SETIMAGE2_TEX4, GX_BP_REG_SETIMAGE2_TEX5,
    GX_BP_REG_SETIMAGE2_TEX6, GX_BP_REG_SETIMAGE2_TEX7};
u8 GXTexImage3Ids[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETIMAGE3_TEX0, GX_BP_REG_SETIMAGE3_TEX1,
    GX_BP_REG_SETIMAGE3_TEX2, GX_BP_REG_SETIMAGE3_TEX3,
    GX_BP_REG_SETIMAGE3_TEX4, GX_BP_REG_SETIMAGE3_TEX5,
    GX_BP_REG_SETIMAGE3_TEX6, GX_BP_REG_SETIMAGE3_TEX7};
u8 GXTexTlutIds[GX_MAX_TEXMAP] = {
    GX_BP_REG_SETTLUT_TEX0, GX_BP_REG_SETTLUT_TEX1, GX_BP_REG_SETTLUT_TEX2,
    GX_BP_REG_SETTLUT_TEX3, GX_BP_REG_SETTLUT_TEX4, GX_BP_REG_SETTLUT_TEX5,
    GX_BP_REG_SETTLUT_TEX6, GX_BP_REG_SETTLUT_TEX7};

// Convert GXTexFilter to the hardware minification filter and back
u8 GX2HWFiltConv[] = {0, 4, 1, 5, 2, 6};
u8 HW2GXFiltConv[] = {GX_NEAR,   GX_NEAR_MIP_NEAR, GX_NEAR_MIP_LIN, GX_NEAR,
                      GX_LINEAR, GX_LIN_MIP_NEAR,  GX_LIN_MIP_LIN};

// Hardware values of the minification filter
#define GX_HW_MINFILTER_LINEAR 4
#define GX_HW_MINFILTER_LIN_MIP_NEAR 5
#define GX_HW_MINFILTER_LIN_MIP_LIN 6

#define __GXLoadTmemConfig(reg, addr)                                          \
    GX_BP_LOAD_REG((reg) << GX_BP_OPCODE_SHIFT | 3 << 18 | 3 << 15 |           \
                   (addr) >> 5)

u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, GXBool mipmap,
                       u8 max_lod) {
    u32 shiftX, shiftY;
    u32 tileBytes;
    u32 size;
    u32 tilesX, tilesY;
    u32 level;

    switch (format) {
    case GX_TF_I4:
    case GX_TF_C4:
    case GX_TF_CMPR:
    case GX_CTF_R4:
    case GX_CTF_Z4: {
        shiftX = 3;
        shiftY = 3;
        break;
    }

    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8:
    case GX_TF_Z8:
    case GX_CTF_RA4:
    case GX_CTF_A8:
    case GX_CTF_R8:
    case GX_CTF_G8:
    case GX_CTF_B8:
    case GX_CTF_Z8M:
    case GX_CTF_Z8L: {
        shiftX = 3;
        shiftY = 2;
        break;
    }

    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
    case GX_TF_RGBA8:
    case GX_TF_C14X2:
    case GX_TF_Z16:
    case GX_TF_Z24X8:
    case GX_CTF_RA8:
    case GX_CTF_RG8:
    case GX_CTF_GB8:
    case GX_CTF_Z16L: {
        shiftX = 2;
        shiftY = 2;
        break;
    }

    default: {
        shiftX = shiftY = 0;
        break;
    }
    }

    if (format == GX_TF_RGBA8 || format == GX_TF_Z24X8) {
        tileBytes = 64;
    } else {
        tileBytes = 32;
    }

    if (mipmap == GX_TRUE) {
        size = 0;

        for (level = 0; level < max_lod; level++) {
            tilesX = (width + (1 << shiftX) - 1) >> shiftX;
            tilesY = (height + (1 << shiftY) - 1) >> shiftY;
            size += tilesX * tilesY * tileBytes;

            if (width == 1 && height == 1) {
                break;
            }

            width = width > 1 ? width >> 1 : 1;
            height = height > 1 ? height >> 1 : 1;
        }
    } else {
        tilesX = (width + (1 << shiftX) - 1) >> shiftX;
        tilesY = (height + (1 << shiftY) - 1) >> shiftY;
        size = tilesX * tilesY * tileBytes;
    }

    return size;
}

void __GetImageTileCount(GXTexFmt fmt, u16 width, u16 height, u32* tilesX,
                         u32* tilesY, u32* planes) {
    u32 shiftX, shiftY;

    switch (fmt) {
    case GX_TF_I4:
    case GX_TF_C4:
    case GX_TF_CMPR:
    case GX_CTF_R4:
    case GX_CTF_Z4: {
        shiftX = 3;
        shiftY = 3;
        break;
    }

    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8:
    case GX_TF_Z8:
    case GX_CTF_RA4:
    case GX_CTF_A8:
    case GX_CTF_R8:
    case GX_CTF_G8:
    case GX_CTF_B8:
    case GX_CTF_Z8M:
    case GX_CTF_Z8L: {
        shiftX = 3;
        shiftY = 2;
        break;
    }

    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
    case GX_TF_RGBA8:
    case GX_TF_C14X2:
    case GX_TF_Z16:
    case GX_TF_Z24X8:
    case GX_CTF_RA8:
    case GX_CTF_RG8:
    case GX_CTF_GB8:
    case GX_CTF_Z16L: {
        shiftX = 2;
        shiftY = 2;
        break;
    }

    default: {
        shiftX = shiftY = 0;
        break;
    }
    }

    if (width == 0) {
        width = 1;
    }

    if (height == 0) {
        height = 1;
    }

    *tilesX = (width + (1 << shiftX) - 1) >> shiftX;
    *tilesY = (height + (1 << shiftY) - 1) >> shiftY;
    *planes = (fmt == GX_TF_RGBA8 || fmt == GX_TF_Z24X8) ? 2 : 1;
}

void GXInitTexObj(GXTexObj* obj, void* image, u16 w, u16 h, GXTexFmt fmt,
                  GXTexWrapMode wrap_s, GXTexWrapMode wrap_t, GXBool mipmap) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;
    u32 shiftX, shiftY;
    u32 tilesX, tilesY;

    memset(impl, 0, sizeof(GXTexObj));

    GX_BP_SET_SETMODE0_WRAPS(impl->mode0, wrap_s);
    GX_BP_SET_SETMODE0_WRAPT(impl->mode0, wrap_t);
    GX_BP_SET_SETMODE0_MAGFILTER(impl->mode0, GX_LINEAR);

    if (mipmap) {
        u8 maxLod;
        u32 levels;

        impl->flags |= GX_TEXOBJ_MIPMAP;

        if (fmt == GX_TF_C4 || fmt == GX_TF_C8 || fmt == GX_TF_C14X2) {
            GX_BP_SET_SETMODE0_MINFILTER(impl->mode0,
                                         GX_HW_MINFILTER_LIN_MIP_NEAR);
        } else {
            GX_BP_SET_SETMODE0_MINFILTER(impl->mode0,
                                         GX_HW_MINFILTER_LIN_MIP_LIN);
        }

        if (w > h) {
            levels = 31 - __cntlzw(w);
        } else {
            levels = 31 - __cntlzw(h);
        }

        maxLod = 16.0f * levels;
        GX_BP_SET_SETMODE1_MAXLOD(impl->mode1, maxLod);
    } else {
        GX_BP_SET_SETMODE0_MINFILTER(impl->mode0, GX_HW_MINFILTER_LINEAR);
    }

    GX_BP_SET_SETIMAGE0_WIDTH(impl->image0, w - 1);
    GX_BP_SET_SETIMAGE0_HEIGHT(impl->image0, h - 1);
    GX_BP_SET_SETIMAGE0_FORMAT(impl->image0, fmt & 0xF);
    GX_BP_SET_SETIMAGE3_BASE(impl->image3, (u32)image >> 5);
    impl->format = fmt;

    switch (fmt & 0xF) {
    case GX_TF_I4:
    case GX_TF_C4: {
        impl->loadFormat = 1;
        shiftX = 3;
        shiftY = 3;
        break;
    }

    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8: {
        impl->loadFormat = 2;
        shiftX = 3;
        shiftY = 2;
        break;
    }

    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
    case GX_TF_C14X2: {
        impl->loadFormat = 2;
        shiftX = 2;
        shiftY = 2;
        break;
    }

    case GX_TF_RGBA8: {
        impl->loadFormat = 3;
        shiftX = 2;
        shiftY = 2;
        break;
    }

    case GX_TF_CMPR: {
        impl->loadFormat = 0;
        shiftX = 3;
        shiftY = 3;
        break;
    }

    default: {
        impl->loadFormat = 2;
        shiftX = 2;
        shiftY = 2;
        break;
    }
    }

    tilesX = (w + (1 << shiftX) - 1) >> shiftX;
    tilesY = (h + (1 << shiftY) - 1) >> shiftY;
    impl->tileCount = tilesX * tilesY & 0x7FFF;
    impl->flags |= GX_TEXOBJ_NO_TLUT;
}

void GXInitTexObjCI(GXTexObj* obj, void* image, u16 w, u16 h, GXTexFmt fmt,
                    GXTexWrapMode wrap_s, GXTexWrapMode wrap_t, GXBool mipmap,
                    u32 tlut) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;

    GXInitTexObj(obj, image, w, h, fmt, wrap_s, wrap_t, mipmap);
    impl->flags &= ~GX_TEXOBJ_NO_TLUT;
    impl->tlut = tlut;
}

void GXInitTexObjLOD(GXTexObj* obj, GXTexFilter min_filt, GXTexFilter mag_filt,
                     f32 min_lod, f32 max_lod, f32 lod_bias, GXBool bias_clamp,
                     GXBool do_edge_lod, GXAnisotropy max_aniso) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;
    u8 lodBias;
    u8 minLod;
    u8 maxLod;

    if (lod_bias < -4.0f) {
        lod_bias = -4.0f;
    } else if (lod_bias >= 4.0f) {
        lod_bias = 3.99f;
    }

    lodBias = 32.0f * lod_bias;
    GX_BP_SET_SETMODE0_LODBIAS(impl->mode0, lodBias);
    GX_BP_SET_SETMODE0_MAGFILTER(impl->mode0, mag_filt == GX_LINEAR);
    GX_BP_SET_SETMODE0_MINFILTER(impl->mode0, GX2HWFiltConv[min_filt]);
    GX_BP_SET_SETMODE0_DIAGLOD(impl->mode0, !do_edge_lod);
    impl->mode0 &= ~(1 << 17);
    impl->mode0 &= ~(1 << 18);
    GX_BP_SET_SETMODE0_MAXANISO(impl->mode0, max_aniso);
    GX_BP_SET_SETMODE0_LODCLAMP(impl->mode0, bias_clamp);

    if (min_lod < 0.0f) {
        min_lod = 0.0f;
    } else if (min_lod > 10.0f) {
        min_lod = 10.0f;
    }

    minLod = 16.0f * min_lod;

    if (max_lod < 0.0f) {
        max_lod = 0.0f;
    } else if (max_lod > 10.0f) {
        max_lod = 10.0f;
    }

    maxLod = 16.0f * max_lod;
    GX_BP_SET_SETMODE1_MINLOD(impl->mode1, minLod);
    GX_BP_SET_SETMODE1_MAXLOD(impl->mode1, maxLod);
}

void GXInitTexObjWrapMode(GXTexObj* obj, GXTexWrapMode wrap_s,
                          GXTexWrapMode wrap_t) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;

    GX_BP_SET_SETMODE0_WRAPS(impl->mode0, wrap_s);
    GX_BP_SET_SETMODE0_WRAPT(impl->mode0, wrap_t);
}

void GXInitTexObjTlut(GXTexObj* obj, u32 tlut) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;

    impl->tlut = tlut;
}

void GXInitTexObjFilter(GXTexObj* obj, GXTexFilter min_filt,
                        GXTexFilter mag_filt) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;

    GX_BP_SET_SETMODE0_MAGFILTER(impl->mode0, mag_filt == GX_LINEAR);
    GX_BP_SET_SETMODE0_MINFILTER(impl->mode0, GX2HWFiltConv[min_filt]);
}

void GXGetTexObjAll(const GXTexObj* obj, void* image_ptr, u16* width,
                    u16* height, GXTexFmt* format, GXTexWrapMode* wrap_s,
                    GXTexWrapMode* wrap_t, GXBool* mipmap) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    *(u32*)image_ptr = GX_BP_GET_SETIMAGE3_BASE(impl->image3) << 5;
    *width = GX_BP_GET_SETIMAGE0_WIDTH(impl->image0) + 1;
    *height = GX_BP_GET_SETIMAGE0_HEIGHT(impl->image0) + 1;
    *format = impl->format;
    *wrap_s = (GXTexWrapMode)GX_BP_GET_SETMODE0_WRAPS(impl->mode0);
    *wrap_t = (GXTexWrapMode)GX_BP_GET_SETMODE0_WRAPT(impl->mode0);
    *mipmap = impl->flags & GX_TEXOBJ_MIPMAP;
}

u16 GXGetTexObjWidth(const GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return GX_BP_GET_SETIMAGE0_WIDTH(impl->image0) + 1;
}

u16 GXGetTexObjHeight(const GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return GX_BP_GET_SETIMAGE0_HEIGHT(impl->image0) + 1;
}

GXTexFmt GXGetTexObjFmt(const GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return impl->format;
}

GXTexWrapMode GXGetTexObjWrapS(GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return (GXTexWrapMode)GX_BP_GET_SETMODE0_WRAPS(impl->mode0);
}

GXTexWrapMode GXGetTexObjWrapT(GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return (GXTexWrapMode)GX_BP_GET_SETMODE0_WRAPT(impl->mode0);
}

GXBool GXGetTexObjMipMap(const GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return impl->flags & GX_TEXOBJ_MIPMAP;
}

void GXGetTexObjLODAll(const GXTexObj* obj, GXTexFilter* min_filt,
                       GXTexFilter* mag_filt, f32* minLod, f32* maxLod,
                       f32* lodBias, GXBool* biasClampEnable,
                       GXBool* edgeLodEnable, GXAnisotropy* anisotropy) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;
    s16 bias;

    *min_filt = (GXTexFilter)
        HW2GXFiltConv[GX_BP_GET_SETMODE0_MINFILTER(impl->mode0)];
    *mag_filt = (GXTexFilter)GX_BP_GET_SETMODE0_MAGFILTER(impl->mode0);
    *minLod = GX_BP_GET_SETMODE1_MINLOD(impl->mode1) / 16.0f;
    *maxLod = GX_BP_GET_SETMODE1_MAXLOD(impl->mode1) / 16.0f;

    bias = GX_BP_GET_SETMODE0_LODBIAS(impl->mode0);
    *lodBias = (s8)bias / 32.0f;

    *biasClampEnable = GX_BP_GET_SETMODE0_LODCLAMP(impl->mode0);
    *edgeLodEnable = !GX_BP_GET_SETMODE0_DIAGLOD(impl->mode0);
    *anisotropy = (GXAnisotropy)GX_BP_GET_SETMODE0_MAXANISO(impl->mode0);
}

u32 GXGetTexObjTlut(GXTexObj* obj) {
    const GXTexObjImpl* impl = (const GXTexObjImpl*)obj;

    return impl->tlut;
}

void GXLoadTexObjPreLoaded(const GXTexObj* obj, const GXTexRegion* region,
                           GXTexMapID map) {
    GXTexObjImpl* impl = (GXTexObjImpl*)obj;
    GXTexRegionImpl* regionImpl = (GXTexRegionImpl*)region;
    GXTlutRegionImpl* tlutRegion;

    GX_BP_SET_OPCODE(impl->mode0, GXTexMode0Ids[map]);
    GX_BP_SET_OPCODE(impl->mode1, GXTexMode1Ids[map]);
    GX_BP_SET_OPCODE(impl->image0, GXTexImage0Ids[map]);
    GX_BP_SET_OPCODE(regionImpl->image1, GXTexImage1Ids[map]);
    GX_BP_SET_OPCODE(regionImpl->image2, GXTexImage2Ids[map]);
    GX_BP_SET_OPCODE(impl->image3, GXTexImage3Ids[map]);

    GX_BP_LOAD_REG(impl->mode0);
    GX_BP_LOAD_REG(impl->mode1);
    GX_BP_LOAD_REG(impl->image0);
    GX_BP_LOAD_REG(regionImpl->image1);
    GX_BP_LOAD_REG(regionImpl->image2);
    GX_BP_LOAD_REG(impl->image3);

    if (!(impl->flags & GX_TEXOBJ_NO_TLUT)) {
        tlutRegion = (GXTlutRegionImpl*)gxdt->tlutRegionCallback(impl->tlut);
        GX_BP_SET_OPCODE(tlutRegion->tlutObj.tlut, GXTexTlutIds[map]);
        GX_BP_LOAD_REG(tlutRegion->tlutObj.tlut);
    }

    gxdt->texImage0[map] = impl->image0;
    gxdt->texMode0[map] = impl->mode0;
    gxdt->gxDirtyFlags |= GX_DIRTY_SU_TEX;
    gxdt->lastWriteWasXF = FALSE;
}

void GXLoadTexObj(const GXTexObj* obj, GXTexMapID map) {
    GXTexRegion* region = gxdt->texRegionCallback(obj, map);
    GXLoadTexObjPreLoaded(obj, region, map);
}

void GXInitTlutObj(GXTlutObj* obj, void* lut, GXTlutFmt fmt, u16 numEntries) {
    GXTlutObjImpl* impl = (GXTlutObjImpl*)obj;

    impl->tlut = 0;
    GX_BP_SET_SETTLUT_FORMAT(impl->tlut, fmt);
    GX_BP_SET_TMEMTLUTSRC_BASE(impl->tlutSrc, (u32)lut >> 5);
    GX_BP_SET_OPCODE(impl->tlutSrc, GX_BP_REG_TMEMTLUTSRC);
    impl->numEntries = numEntries;
}

void GXLoadTlut(const GXTlutObj* obj, u32 id) {
    GXTlutObjImpl* impl = (GXTlutObjImpl*)obj;
    GXTlutRegionImpl* region = (GXTlutRegionImpl*)gxdt->tlutRegionCallback(id);

    __GXFlushTextureState();
    GX_BP_LOAD_REG(impl->tlutSrc);
    GX_BP_LOAD_REG(region->tlutDst);
    __GXFlushTextureState();

    GX_BP_SET_SETTLUT_TMEMOFS(impl->tlut,
                              GX_BP_GET_TMEMTLUTDST_TMEMOFS(region->tlutDst));
    region->tlutObj = *impl;
}

void GXInitTexCacheRegion(GXTexRegion* pRegion, GXBool is_32b_mipmap,
                          u32 tmem_even, GXTexCacheSize size_even, u32 tmem_odd,
                          GXTexCacheSize size_odd) {
    GXTexRegionImpl* impl = (GXTexRegionImpl*)pRegion;
    u32 cacheSize;

    switch (size_even) {
    case GX_TEXCACHE_32K: {
        cacheSize = 3;
        break;
    }

    case GX_TEXCACHE_128K: {
        cacheSize = 4;
        break;
    }

    case GX_TEXCACHE_512K: {
        cacheSize = 5;
        break;
    }
    }

    impl->image1 = 0;
    GX_BP_SET_SETIMAGE1_TMEMOFS(impl->image1, tmem_even >> 5);
    GX_BP_SET_SETIMAGE1_CACHEWIDTH(impl->image1, cacheSize);
    GX_BP_SET_SETIMAGE1_CACHEHEIGHT(impl->image1, cacheSize);

    switch (size_odd) {
    case GX_TEXCACHE_32K: {
        cacheSize = 3;
        break;
    }

    case GX_TEXCACHE_128K: {
        cacheSize = 4;
        break;
    }

    case GX_TEXCACHE_512K: {
        cacheSize = 5;
        break;
    }

    case GX_TEXCACHE_NONE: {
        cacheSize = 0;
        break;
    }
    }

    impl->image2 = 0;
    GX_BP_SET_SETIMAGE1_TMEMOFS(impl->image2, tmem_odd >> 5);
    GX_BP_SET_SETIMAGE1_CACHEWIDTH(impl->image2, cacheSize);
    GX_BP_SET_SETIMAGE1_CACHEHEIGHT(impl->image2, cacheSize);

    impl->is32bMipmap = is_32b_mipmap;
    impl->isCached = TRUE;
}

void GXInitTlutRegion(GXTlutRegion* pRegion, u32 tmem_addr,
                      GXTlutSize tlut_size) {
    GXTlutRegionImpl* impl = (GXTlutRegionImpl*)pRegion;

    // Palettes are in the high half of TMEM
    tmem_addr -= 0x80000;

    impl->tlutDst = 0;
    GX_BP_SET_TMEMTLUTDST_TMEMOFS(impl->tlutDst, tmem_addr >> 9);
    GX_BP_SET_TMEMTLUTDST_COUNT(impl->tlutDst, tlut_size);
    GX_BP_SET_OPCODE(impl->tlutDst, GX_BP_REG_TMEMTLUTDST);
}

void GXInvalidateTexAll(void) {
    __GXFlushTextureState();
    GX_BP_LOAD_REG(GX_BP_REG_TMEMTEXINVALIDATE << GX_BP_OPCODE_SHIFT | 0x1000);
    GX_BP_LOAD_REG(GX_BP_REG_TMEMTEXINVALIDATE << GX_BP_OPCODE_SHIFT | 0x1100);
    __GXFlushTextureState();
}

GXTexRegionCallback GXSetTexRegionCallback(GXTexRegionCallback callback) {
    GXTexRegionCallback old = gxdt->texRegionCallback;
    gxdt->texRegionCallback = callback;
    return old;
}

GXTlutRegionCallback GXSetTlutRegionCallback(GXTlutRegionCallback callback) {
    GXTlutRegionCallback old = gxdt->tlutRegionCallback;
    gxdt->tlutRegionCallback = callback;
    return old;
}

void GXSetTexCoordScaleManually(GXTexCoordID coord, GXBool enable, u16 ss,
                                u16 ts) {
    gxdt->tcsManual = (gxdt->tcsManual & ~(1 << coord)) | (enable << coord);

    if (enable) {
        GX_BP_SET_SU_SIZE_SCALE(gxdt->txcRegs[coord], (u16)(ss - 1));
        GX_BP_SET_SU_SIZE_SCALE(gxdt->txcRegsT[coord], (u16)(ts - 1));

        GX_BP_LOAD_REG(gxdt->txcRegs[coord]);
        GX_BP_LOAD_REG(gxdt->txcRegsT[coord]);
        gxdt->lastWriteWasXF = FALSE;
    }
}

void GXSetTexCoordCylWrap(GXTexCoordID coord, GXBool s_enable,
                          GXBool t_enable) {
    GX_BP_SET_SU_SIZE_RANGEBIAS(gxdt->txcRegs[coord], s_enable);
    GX_BP_SET_SU_SIZE_RANGEBIAS(gxdt->txcRegsT[coord], t_enable);

    if (gxdt->tcsManual & (1 << coord)) {
        GX_BP_LOAD_REG(gxdt->txcRegs[coord]);
        GX_BP_LOAD_REG(gxdt->txcRegsT[coord]);
        gxdt->lastWriteWasXF = FALSE;
    }
}

void __SetSURegs(u32 map, u32 coord) {
    u32 mode0;
    u32 width = GX_BP_GET_SETIMAGE0_WIDTH(gxdt->texImage0[map]);
    u32 height = GX_BP_GET_SETIMAGE0_HEIGHT(gxdt->texImage0[map]);
    u32* suS = &gxdt->txcRegs[coord];
    GXBool repeatS;
    GXBool repeatT;

    GX_BP_SET_SU_SIZE_SCALE(*suS, width);
    GX_BP_SET_SU_SIZE_SCALE(gxdt->txcRegsT[coord], height);

    mode0 = gxdt->texMode0[map];
    repeatS = GX_BP_GET_SETMODE0_WRAPS(mode0) == GX_REPEAT;
    repeatT = GX_BP_GET_SETMODE0_WRAPT(mode0) == GX_REPEAT;
    GX_BP_SET_SU_SIZE_RANGEBIAS(*suS, repeatS);
    GX_BP_SET_SU_SIZE_RANGEBIAS(gxdt->txcRegsT[coord], repeatT);

    GX_BP_LOAD_REG(*suS);
    GX_BP_LOAD_REG(gxdt->txcRegsT[coord]);
    gxdt->lastWriteWasXF = FALSE;
}

void __GXSetSUTexRegs(void) {
    u32 numTevStages;
    u32 numIndStages;
    u32 i;
    u32 map;
    u32 coord;
    u32* tref;

    if (gxdt->tcsManual == 0xFF) {
        return;
    }

    numTevStages = GX_BP_GET_GENMODE_NUMTEVSTAGES(gxdt->genMode) + 1;
    numIndStages = GX_BP_GET_GENMODE_NUMINDSTAGES(gxdt->genMode);

    for (i = 0; i < numIndStages; i++) {
        switch (i) {
        case GX_INDTEXSTAGE0: {
            map = GX_BP_GET_RAS1_IREF_MAP0(gxdt->ras1_iref);
            coord = GX_BP_GET_RAS1_IREF_TXC0(gxdt->ras1_iref);
            break;
        }

        case GX_INDTEXSTAGE1: {
            map = GX_BP_GET_RAS1_IREF_MAP1(gxdt->ras1_iref);
            coord = GX_BP_GET_RAS1_IREF_TXC1(gxdt->ras1_iref);
            break;
        }

        case GX_INDTEXSTAGE2: {
            map = GX_BP_GET_RAS1_IREF_MAP2(gxdt->ras1_iref);
            coord = GX_BP_GET_RAS1_IREF_TXC2(gxdt->ras1_iref);
            break;
        }

        case GX_INDTEXSTAGE3: {
            map = GX_BP_GET_RAS1_IREF_MAP3(gxdt->ras1_iref);
            coord = GX_BP_GET_RAS1_IREF_TXC3(gxdt->ras1_iref);
            break;
        }
        }

        if (!(gxdt->tcsManual & (1 << coord))) {
            __SetSURegs(map, coord);
        }
    }

    for (i = 0; i < numTevStages; i++) {
        tref = &gxdt->tref[i / 2];
        map = gxdt->texMapId[i] & ~GX_TEX_DISABLE;

        if (i & 1) {
            coord = GX_BP_GET_RAS1_TREF_TEXCOORD_ODD(*tref);
        } else {
            coord = GX_BP_GET_RAS1_TREF_TEXCOORD_EVEN(*tref);
        }

        if (map != GX_TEXMAP_NULL && !(gxdt->tcsManual & (1 << coord)) &&
            (gxdt->tcsEnabled & (1 << i))) {
            __SetSURegs(map, coord);
        }
    }
}

void __GXSetTmemConfig(u32 config) {
    switch (config) {
    case 2: {
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX0, 0x00000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX0, 0x80000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX1, 0x10000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX1, 0x90000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX2, 0x20000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX2, 0xA0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX3, 0x30000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX3, 0xB0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX4, 0x40000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX4, 0x88000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX5, 0x50000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX5, 0x98000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX6, 0x60000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX6, 0xA8000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX7, 0x70000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX7, 0xB8000);
        break;
    }

    case 1: {
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX0, 0x00000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX0, 0x80000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX1, 0x10000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX1, 0x90000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX2, 0x20000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX2, 0xA0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX3, 0x30000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX3, 0xB0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX4, 0x40000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX4, 0xC0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX5, 0x50000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX5, 0xD0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX6, 0x60000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX6, 0xE0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX7, 0x70000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX7, 0xF0000);
        break;
    }

    case 0:
    default: {
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX0, 0x00000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX0, 0x80000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX1, 0x08000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX1, 0x88000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX2, 0x10000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX2, 0x90000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX3, 0x18000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX3, 0x98000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX4, 0x20000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX4, 0xA0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX5, 0x28000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX5, 0xA8000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX6, 0x30000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX6, 0xB0000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE1_TEX7, 0x38000);
        __GXLoadTmemConfig(GX_BP_REG_SETIMAGE2_TEX7, 0xB8000);
        break;
    }
    }
}
