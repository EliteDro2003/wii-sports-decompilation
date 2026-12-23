// The order of these headers sets the order of the vtables.
// clang-format off
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpDrawPathSV.h>
#include <Pack/RPGraphics/RPGrpDrawPathHDR.h>
#include <Pack/RPGraphics/RPGrpDrawPathDOF.h>
#include <Pack/RPGraphics/RPGrpDrawPathBloom.h>
#include <Pack/RPGraphics/RPGrpDrawPathXluSnap.h>
// clang-format on

#include <Pack/RPGraphics/RPGrpDrawPathLightMap.h>
#include <Pack/RPGraphics/RPGrpDrawPathShadowTexture.h>
#include <Pack/RPGraphics/RPGrpModelScene.h>

RPGrpDrawPathManager*
RPGrpDrawPathManager::Construct(u32 pathFlags, RPGrpModelScene* pModelScene) {

    return new RPGrpDrawPathManager(pathFlags, pModelScene);
}

RPGrpDrawPathManager::RPGrpDrawPathManager(u32 pathFlags,
                                           RPGrpModelScene* pModelScene)
    : unkC(1),
      mpModelScene(pModelScene),
      mpCallback(NULL) {

    EGG::ScnRenderer* pRenderer = pModelScene->GetScnRenderer();

    mpDrawPathLightMap = NULL;
    mpDrawPathShadowTexture = NULL;
    mpDrawPathXluSnap = NULL;
    mpDrawPathSV = NULL;
    mpDrawPathHDR = NULL;
    mpDrawPathBloom = NULL;
    mpDrawPathDOF = NULL;

    if (pathFlags & EFlag_DrawPathSV) {
        mpDrawPathSV = RPGrpDrawPath::Construct<RPGrpDrawPathSV>(pRenderer);
    }

    if (pathFlags & EFlag_DrawPathHDR) {
        mpDrawPathHDR = RPGrpDrawPath::Construct<RPGrpDrawPathHDR>(pRenderer);
    }

    if (pathFlags & EFlag_DrawPathDOF) {
        mpDrawPathDOF = RPGrpDrawPath::Construct<RPGrpDrawPathDOF>(pRenderer);
    }

    if (pathFlags & EFlag_DrawPathBloom) {
        mpDrawPathBloom =
            RPGrpDrawPath::Construct<RPGrpDrawPathBloom>(pRenderer);

        if (pRenderer->getDrawPathBase(EGG::ScnRenderer::cDrawPath_SV) !=
            NULL) {
            static_cast<EGG::DrawPathShadowVolume*>(
                pRenderer->getDrawPathBase(EGG::ScnRenderer::cDrawPath_SV))
                ->setKeepAlpha();
        }
    }

    if (pathFlags & EFlag_DrawPathXluSnap) {
        mpDrawPathXluSnap =
            RPGrpDrawPath::Construct<RPGrpDrawPathXluSnap>(pRenderer);
    }

    if (pathFlags & EFlag_DrawPathLightMap) {
        mpDrawPathLightMap =
            RPGrpDrawPath::Construct<RPGrpDrawPathLightMap>(pRenderer);
    }

    if (pathFlags & EFlag_DrawPathShadowTexture) {
        mpDrawPathShadowTexture =
            RPGrpDrawPath::Construct<RPGrpDrawPathShadowTexture>(pRenderer);
    }

    createScnProc(ETiming_Max, NULL);

    static const u32 timings[ETiming_Max] = {
        EGG::ScnRenderer::cTiming_Opa4th, EGG::ScnRenderer::cTiming_Xlu1st,
        EGG::ScnRenderer::cTiming_Opa1st, EGG::ScnRenderer::cTiming_Opa2nd,
        EGG::ScnRenderer::cTiming_Opa3rd, EGG::ScnRenderer::cTiming_Xlu2nd,
    };

    for (int i = 0; i < ETiming_Max; i++) {
        u16 priority = pRenderer->getLocalPriorityMax();
        pRenderer->setLocalPriorityScnProc(this, timings[i], priority, i);
    }
}

void RPGrpDrawPathManager::scnProcDraw(u16 idx) {
    if (mpCallback == NULL) {
        return;
    }

    // The timing after the shadow volumes is only used when they are on
    if (idx == ETiming_AfterSV &&
        (mpDrawPathSV == NULL || !mpDrawPathSV->IsEnable())) {
        return;
    }

    mpCallback->DrawProc(idx);
}
