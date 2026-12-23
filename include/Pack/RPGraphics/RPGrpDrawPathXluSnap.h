#ifndef RP_GRAPHICS_DRAW_PATH_XLU_SNAP_H
#define RP_GRAPHICS_DRAW_PATH_XLU_SNAP_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpDrawPath.h>

#include <egg/gfxe.h>

//! @addtogroup rp_graphics
//! @{

class RPGrpDrawPathXluSnap : public RPGrpDrawPath {
public:
    RPGrpDrawPathXluSnap(EGG::ScnRenderer* pRenderer)
        : RPGrpDrawPath(pRenderer, pRenderer->getDrawPathBase(
                                       EGG::ScnRenderer::cDrawPath_XluSnap)) {

        mpXluSnap = static_cast<EGG::DrawPathXluSnap*>(
            pRenderer->getDrawPathBase(EGG::ScnRenderer::cDrawPath_XluSnap));
    }

    /**
     * @brief Destructor
     */
    virtual ~RPGrpDrawPathXluSnap() override {} // at 0x8

    // NOTE: Name is a guess.
    EGG::DrawPathXluSnap* GetXluSnap() const {
        return mpXluSnap;
    }

    // NOTE: Name is a guess (RPSportsKokeshiMgr).
    void SetAlpha(u8 alpha) {
        mpXluSnap->setAlpha(alpha);
    }

private:
    EGG::DrawPathXluSnap* mpXluSnap; // at 0xC
};

//! @}

#endif
