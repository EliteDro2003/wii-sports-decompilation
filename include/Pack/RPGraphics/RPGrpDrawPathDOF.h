#ifndef RP_GRAPHICS_DRAW_PATH_DOF_H
#define RP_GRAPHICS_DRAW_PATH_DOF_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpDrawPath.h>

#include <egg/gfxe.h>

//! @addtogroup rp_graphics
//! @{

class RPGrpDrawPathDOF : public RPGrpDrawPath {
public:
    RPGrpDrawPathDOF(EGG::ScnRenderer* pRenderer)
        : RPGrpDrawPath(pRenderer, pRenderer->getDrawPathBase(
                                       EGG::ScnRenderer::cDrawPath_DOF)) {

        mpDOF = static_cast<EGG::DrawPathDOF*>(
            pRenderer->getDrawPathBase(EGG::ScnRenderer::cDrawPath_DOF));

        mpDOF->setType(EGG::DrawPathDOF::cType_CopyZ);
    }

    /**
     * @brief Destructor
     */
    virtual ~RPGrpDrawPathDOF() override {} // at 0x8

    // NOTE: Names are guesses (Tennis cameras).

    void SetFocusDist(f32 dist) {
        mpDOF->setFocusDist(dist);
    }
    void SetFocusRange(f32 range) {
        mpDOF->setFocusRange(range);
    }
    void SetBlurRadius(f32 radius) {
        mpDOF->setBlurRadius(radius);
    }

private:
    EGG::DrawPathDOF* mpDOF; // at 0xC
};

//! @}

#endif
