#ifndef RP_GRAPHICS_VIEW_RENDER_3D_H
#define RP_GRAPHICS_VIEW_RENDER_3D_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpView.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpCamera;

/**
 * @brief View that draws a model scene with a camera
 *
 * RPGrpRenderer::CreateView3D creates it. PrepareDraw clears the view's area
 * and gives the camera to the model scene. Draw then draws the model scene,
 * together with its effects and the render passes of the draw objects.
 */
class RPGrpViewRender3D : public RPGrpView {
public:
    explicit RPGrpViewRender3D(u8 no);

    /**
     * @brief Gets the type of this view
     */
    virtual EType GetType() const override { // at 0xC
        return EType_Render3D;
    }

    virtual RPGrpCamera* AttachCamera(RPGrpCamera* pCamera) override; // at 0x10

    /**
     * @brief Gets the camera currently attached to this view
     */
    virtual RPGrpCamera* GetCamera() const override { // at 0x14
        return mpCamera;
    }

    virtual void Calc() override;          // at 0x1C
    virtual void PrepareDraw() override;   // at 0x20
    virtual void Draw() override;          // at 0x24
    virtual void PrepareDrawGX() override; // at 0x28

private:
    //! Camera attached to this view (NULL: the default camera)
    RPGrpCamera* mpCamera; // at 0x20

    u8 unk24; // at 0x24, set to 0 and not read
};

//! @}

#endif
