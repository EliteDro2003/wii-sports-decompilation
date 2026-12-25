#ifndef RP_GRAPHICS_VIEW_RENDER_2D_H
#define RP_GRAPHICS_VIEW_RENDER_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpView.h>

//! @addtogroup rp_graphics
//! @{

/**
 * @brief Renderer view for 2D graphics
 */
class RPGrpViewRender2D : public RPGrpView {
public:
    explicit RPGrpViewRender2D(u8 no);

    /**
     * @brief Gets the type of this view
     */
    virtual EType GetType() const override { // at 0xC
        return EType_Render2D;
    }

    virtual void Configure() override;   // at 0x18
    virtual void PrepareDraw() override; // at 0x20
    virtual void Draw() override;        // at 0x24
};

//! @}

#endif
