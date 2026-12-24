#ifndef RP_KERNEL_KOKESHI_ICON_H
#define RP_KERNEL_KOKESHI_ICON_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysAvatar.h>
#include <Pack/RPKernel/RPSysKokeshiManager.h>

#include <RVLFaceLib.h>

#include <egg/core.h>
#include <egg/gfx.h>

#include <nw4r/g3d.h>

#include <revolution/GX.h>

//! @addtogroup rp_kernel
//! @{

/**
 * @brief Picture of a Mii's face or of the back of its head, as a texture
 *
 * The constructor makes the picture at once. It creates the face model in a
 * temporary heap, draws it into the top left corner of the framebuffer, copies
 * that corner to a texture and deletes the model again. A layout can then show
 * the texture (GetResTIMG).
 *
 * The settings in RPSysKokeshiGenInfo choose the Mii, the size, the background
 * color, the camera view and an optional outline. With oversampling, the
 * picture is drawn at twice the size and made smaller by the copy.
 */
class RPSysKokeshiIcon : public RPSysAvatar {
public:
    explicit RPSysKokeshiIcon(const RPSysKokeshiGenInfo* pGenInfo);
    virtual ~RPSysKokeshiIcon() override; // at 0x8

    virtual void LoadResource(const RPSysKokeshiOverloadInfo* pOverloadInfo =
                                  NULL) override;      // at 0xC
    virtual void ApplyLightTexture(u8 scene) override; // at 0x10

    EGG::ResTIMG* GetResTIMG();

    /**
     * @brief Gets the texture with the picture
     */
    EGG::CapTexture* GetCapTexture() const {
        return mpCapTexture;
    }

    /**
     * @brief Gets the file name of the specified lightmap texture
     *
     * @param i Lightmap texture index
     */
    static const char* GetLightMapFileName(u8 i) {
        return cLightTextureFileNames[i];
    }

private:
    static void SetupModel(RPGrpModel* pModel);

    void InitCapTexture(u16 width, u16 height, GXTexFmt format);

    void SetupCamera(nw4r::g3d::Camera cam, u16 width, u16 height,
                     RPSysKokeshiManager::IconView view);

    void BeginMakeTexture() const;

    void MakeTexture(RPGrpModel* pModel, const RPSysKokeshiLocation& location,
                     EGG::Allocator* pAllocator, u16 width, u16 height,
                     GXTexFmt format, RFLIconBGType bgType, GXColor bgColor,
                     RPSysKokeshiManager::IconView view);

    void EndMakeTexture() const;

    void MakeEdge();

    void ModifyBgColor(const RPSysKokeshiLocation& location, u16 width,
                       u16 height, GXTexFmt format, RFLIconBGType bgType,
                       GXColor bgColor);

    void Construct();

private:
    //! Size of a single pixel, in bytes (icons only support 16-bit)
    static const u32 cPixelSize = sizeof(u16);

private:
    //! Lightmap texture file names
    static const char*
        cLightTextureFileNames[RPSysKokeshiManager::cLightMap_Max];

private:
    //! Texture with the picture
    EGG::CapTexture* mpCapTexture; // at 0xA4
};

//! @}

#endif
