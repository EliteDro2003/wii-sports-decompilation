#include <Pack/RPGraphics.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlDohGraphSun.h>

#include <egg/gfxe.h>

#include <cmath>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

static inline void ConvertToCanvasLU(const RPGrpScreen* pScreen, f32 x,
                                     f32 y, f32* pX, f32* pY) {
    if (pScreen->GetCanvasMode() == EGG::Frustum::CANVAS_LU) {
        *pX = x;
        *pY = y;
    } else if (pScreen->GetCanvasMode() == EGG::Frustum::CANVAS_CC) {
        pScreen->ConvertFromCanvasCC(x, y, pX, pY);
    }
}

static inline void SetVec(nw4r::math::VEC3* pVec, f32 x, f32 y, f32 z) {
    pVec->x = x;
    pVec->y = y;
    pVec->z = z;
}

static inline f32 CalcRate(f32 x, f32 start) {
    f32 t;
    if (x <= start) {
        t = 0.0f;
    } else if (x >= 1.0f) {
        t = 1.0f;
    } else {
        t = (x - start) / (1.0f - start);
    }
    return t;
}

static inline f32 CalcRate2(f32 x, f32 start) {
    if (x <= start) {
        return 0.0f;
    }
    if (x >= 1.0f) {
        return 1.0f;
    }
    return (x - start) / (1.0f - start);
}

static inline void ApplyTVRatio(f32* pX, f32* pY) {
    *pX *= EGG::Screen::GetTVModeRatioX();
    *pY *= EGG::Screen::GetTVModeRatioY();
}

static inline void ApplyTVRatio2(nw4r::math::VEC3* pPos) {
    pPos->x *= EGG::Screen::GetTVModeRatioX();
    pPos->y *= EGG::Screen::GetTVModeRatioY();
}

static inline f32 CalcPixelSize(const RPGrpScreen* pScreen, f32 size,
                                f32 z) {
    f32 invTan = 1.0f / pScreen->GetTanFovy();
    return 0.5f * pScreen->GetSize().y * (size * invTan) /
           nw4r::math::FAbs(z);
}

static inline f32 CalcPixelSize2(const RPGrpScreen* pScreen, f32 size) {
    f32 invTan = 1.0f / pScreen->GetTanFovy();
    return 0.5f * pScreen->GetSize().y * (size * invTan);
}

static inline void SetModelVisible(RPGrpModel* pModel, bool visible) {
    pModel->SetVisible(visible);
}

static inline f32 LerpT(f32 t, f32 a, f32 b) {
    return a * (1.0f - t) + b * t;
}

static inline f32 LerpR(f32 a, f32 b, f32 t) {
    f32 r = a * (1.0f - t) + b * t;
    return r;
}

static inline f32 LerpS(f32 a, f32 b, f32 t) {
    f32 s = 1.0f - t;
    return a * s + b * t;
}

static inline bool IsEntryVisibleRef(const RPUtlDohGraphSun::Entry& rEntry,
                                     u8 viewID) {
    bool visible = false;

    if (rEntry.viewID == viewID && rEntry.enable) {
        visible = true;
    }

    return visible;
}

static inline bool IsEntryVisibleI(const RPUtlDohGraphSun::Entry* pEntries,
                                   int i, u8 viewID) {
    bool visible = false;

    if (pEntries[i].viewID == viewID && pEntries[i].enable) {
        visible = true;
    }

    return visible;
}

static inline bool IsEntryVisible(const RPUtlDohGraphSun::Entry* pEntry,
                                  u8 viewID) {
    bool visible = false;

    if (pEntry->viewID == viewID && pEntry->enable) {
        visible = true;
    }

    return visible;
}

RPUtlDohGraphSun::RPUtlDohGraphSun(u8 viewNum)
    : mViewNum(viewNum), mpEntries(NULL) {
    mSunSize = 250.0f;
    mSampleRadius = 50.0f;
    mLensDistance = -350.0f;
    mGlareStart = 0.32f;
    mLensStart = 0.4f;
    mGlareScale = 1.0f;
    mLensScale = 0.125f;
    mLensScaleMin = 0.43f;
    mLensDepthScale = 0.7f;
    mLensDepthMin = 1.0f;
    mVisibilityRate = 0.1f;
    mSunAlpha = 80;
    mConeScale = 1.0f;

    mpEntries = new Entry[viewNum];

    for (int i = 0; i < viewNum; i++) {
        mpEntries[i].pSunModel = NULL;
        mpEntries[i].pLensModel = NULL;
        mpEntries[i].viewID = -1;
    }
}

void RPUtlDohGraphSun::CreateModel() {
    RPGrpHandle sunHandle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(
            RP_GET_INSTANCE(RPSysResourceManager)->GetStaticCommonArchive(),
            "G3D/sun.brres"));

    RPGrpHandle lensHandle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(
            RP_GET_INSTANCE(RPSysResourceManager)->GetStaticCommonArchive(),
            "G3D/lensfx.brres"));

    for (int i = 0; i < mViewNum; i++) {
        mpEntries[i].pSunModel =
            RPGrpModel::Construct(sunHandle, "sun_model", mViewNum, 0, 0);
        mpEntries[i].pSunModel->CreateBoundingInfo(
            RPGrpModel::BoundOption_Sphere);

        mpEntries[i].pSunModel->GetModelAnm()->CreateBuffer(
            RPGrpModelAnm::Anm_TexSrt, 1);
        mpEntries[i].pSunModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_TexSrt, 0, sunHandle, "sun_model");
        mpEntries[i].pSunModel->GetModelAnm()->Start(
            RPGrpModelAnm::Anm_TexSrt, 0);

        mpEntries[i].pSunModel->SetCallback(this);

        mpEntries[i].pLensModel =
            RPGrpModel::Construct(lensHandle, "sun_lensfx", mViewNum, 0, 0);
        mpEntries[i].pLensModel->CreateBoundingInfo(
            RPGrpModel::BoundOption_Sphere);
    }
}

void RPUtlDohGraphSun::Reset() {
    mSunRadius = 0.0f;

    for (int i = 0; i < mViewNum; i++) {
        if (mpEntries[i].viewID == -1) {
            continue;
        }

        mpEntries[i].pSunModel->SetBaseScale(1.0f);
        mpEntries[i].pSunModel->Calc();

        RPGrpModelBoundingInfo* pInfo =
            mpEntries[i].pSunModel->GetBoundingInfo();
        mSunRadius = pInfo->getShapeSphere().r;

        mpEntries[i].screenPos.z = 0.0f;
        mpEntries[i].screenPos.y = 0.0f;
        mpEntries[i].screenPos.x = 0.0f;

        mpEntries[i].screenMin.x = -1000.0f;
        mpEntries[i].screenMax.x = 1000.0f;
        mpEntries[i].screenMin.y = -1000.0f;
        mpEntries[i].screenMax.y = 1000.0f;

        mpEntries[i].visibility = 1.0f;
        mpEntries[i].centerVisible = true;
        mpEntries[i].glare = 0.0f;
        mpEntries[i].enable = true;
    }
}

void RPUtlDohGraphSun::Calc(const nw4r::math::VEC3& rPos) {
    nw4r::math::MTX34 sunMtx;
    nw4r::math::MTX34 lensMtx;
    nw4r::math::VEC3 viewPos;
    nw4r::math::VEC3 lensOfs;
    nw4r::math::VEC3 lensPos;
    nw4r::math::VEC3 dir;

    mPos = rPos;

    for (int i = 0; i < mViewNum; i++) {
        Entry* pEntry = &mpEntries[i];

        if (pEntry->viewID == -1 || !pEntry->enable) {
            continue;
        }

        RPGrpView* pView = RPGrpRenderer::GetCurrent()->GetView(
            static_cast<u8>(pEntry->viewID));
        RPGrpCamera* pCamera = pView->GetEnableCamera();
        RPGrpScreen* pScreen = pView->GetEnableScreen();

        PSMTXMultVec(pCamera->GetViewMtx(), mPos, viewPos);
        pScreen->GetViewToScreen(&pEntry->screenPos, viewPos);

        ConvertToCanvasLU(pScreen, pEntry->screenPos.x, pEntry->screenPos.y,
                          &pEntry->screenPos.x, &pEntry->screenPos.y);

        pEntry->screenPos.x *= EGG::Screen::GetTVModeRatioX();
        pEntry->screenPos.y *= EGG::Screen::GetTVModeRatioY();

        const EGG::Screen::DataEfb& rEfb = pScreen->GetDataEfb();
        pEntry->screenMin.x = rEfb.vp.x;
        pEntry->screenMin.y = rEfb.vp.y;
        pEntry->screenMax.x = rEfb.vp.x + rEfb.vp.width;
        pEntry->screenMax.y = rEfb.vp.y + rEfb.vp.height;

        PSMTXTrans(sunMtx, rPos.x, rPos.y, rPos.z);

        SetVec(&lensOfs, 0.0f, 0.0f, mLensDistance);
        PSMTXMultVec(pCamera->GetWorldMtx(), lensOfs, lensPos);
        PSMTXTrans(lensMtx, lensPos.x, lensPos.y, lensPos.z);

        nw4r::math::VEC3Sub(&dir, &lensPos, &mPos);
        nw4r::math::VEC3Scale(&dir, &dir,
                              1.0f / nw4r::math::VEC3Len(&dir));

        lensMtx._02 = dir.x;
        lensMtx._12 = dir.y;
        lensMtx._22 = dir.z;

        lensMtx._01 = pCamera->GetUp().x;
        lensMtx._11 = pCamera->GetUp().y;
        lensMtx._21 = pCamera->GetUp().z;

        RPUtlDohMath::MTX34Normalize(&lensMtx, &lensMtx,
                                     RPUtlDohMath::AxisOrder_ZY);

        f32 dot = nw4r::math::VEC3Dot(&dir, &pCamera->GetForward());

        f32 t = CalcRate(dot, mGlareStart);

        f32 glare = mGlareScale * (pEntry->visibility * (t * (2.0f - t)));
        if (glare > 1.0f) {
            glare = 1.0f;
        }

        f32 ofs = !pEntry->centerVisible ? 0.3f : 0.0f;

        pEntry->glare = pEntry->visibility - ofs;
        if (pEntry->glare < 0.0f) {
            pEntry->glare = 0.0f;
        }

        f32 pixels = CalcPixelSize2(pScreen, mSunRadius) / nw4r::math::FAbs(viewPos.z);

        if (pixels > 0.0f) {
            f32 scale = mSunSize / pixels;
            if (scale < 0.01f) {
                scale = 0.01f;
            }

            pEntry->pSunModel->SetBaseScale(scale, scale, scale);
        }

        RPGrpModel* pSun = pEntry->pSunModel;
        RPGrpModelMaterial* pMaterial = pSun->GetMaterial("_mat24");
        pMaterial->SetTevColorAlpha(RPGrpModelMaterial::ETevColor_Reg0,
                                    mSunAlpha);
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);

        if (pEntry->pSunModel->GetScnObj() != NULL) {
            pEntry->pSunModel->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &sunMtx);
        }

        pEntry->pSunModel->UpdateFrame();
        pEntry->pSunModel->Calc();
        pEntry->pSunModel->Entry();

        u8 alpha = 255.0f * glare;
        for (u16 j = 0; j < pEntry->pLensModel->GetMaterialNum(); j++) {
            RPGrpModelMaterial* pLensMat = pEntry->pLensModel->GetMaterial(j);
            pLensMat->SetTevColorAlpha(RPGrpModelMaterial::ETevColor_Reg0,
                                       alpha);
            pLensMat->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
        }

        f32 u = CalcRate(dot, mLensStart);

        f32 size = LerpT(u * pEntry->visibility, mLensScaleMin, 1.0f);
        size *= mLensScale;
        f32 depth =
            mLensDepthScale * (mLensScale * LerpT(u, mLensDepthMin, 1.0f));

        nw4r::math::VEC3 lensScale(size, size, depth);
        pEntry->pLensModel->SetBaseScale(lensScale);

        if (pEntry->pLensModel->GetScnObj() != NULL) {
            pEntry->pLensModel->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &lensMtx);
        }

        pEntry->pLensModel->UpdateFrame();
        pEntry->pLensModel->Calc();
        pEntry->pLensModel->Entry();
    }
}

static inline f32 Lerp(f32 a, f32 b, f32 t) {
    return a * (1.0f - t) + b * t;
}

void RPUtlDohGraphSun::Draw() {
    if (RPGrpRenderer::GetDrawPass() == 2) {
        u8 viewID = RPGrpRenderer::GetCurrentViewID();

        for (int i = 0; i < mViewNum; i++) {
            bool visible = IsEntryVisible(&mpEntries[i], viewID);
            mpEntries[i].pSunModel->SetVisible(visible);
            mpEntries[i].pLensModel->SetVisible(visible);
        }
    } else if (RPGrpRenderer::GetDrawPass() == 4) {
        CalcVisibility();
    }
}

void RPUtlDohGraphSun::CalcVisibility() {
    for (int i = 0; i < mViewNum; i++) {
        Entry* pEntry = &mpEntries[i];

        if (pEntry->viewID == -1 || !pEntry->enable) {
            continue;
        }

        if (pEntry->screenPos.z <= 0.0f || 1.0f <= pEntry->screenPos.z) {
            pEntry->visibility = 0.0f;
            continue;
        }

        f32 hits = 0.0f;
        pEntry->centerVisible = false;
        int total = 0;

        for (int ring = 0; ring < 6; ring++) {
            f32 t = ring / 5.0f;
            int num = Lerp(1.0f, 32.0f, t);
            f32 radius = mSampleRadius * t;

            for (int j = 0; j < num; j++) {
                f32 s, c;
                nw4r::math::SinCosRad(&s, &c,
                                      3.1415927f * (2.0f * j) / num);

                bool inside = false;
                f32 x = radius * c + pEntry->screenPos.x;
                f32 y = radius * s + pEntry->screenPos.y;

                if (pEntry->screenMin.x <= x && x <= pEntry->screenMax.x &&
                    pEntry->screenMin.y <= y && y <= pEntry->screenMax.y) {
                    inside = true;
                    hits += 1.0f;
                }

                if (num == 1) {
                    pEntry->centerVisible = inside;
                }

                total++;
            }
        }

        hits /= total;
        pEntry->visibility = LerpT(mVisibilityRate, pEntry->visibility, hits);
    }
}

void RPUtlDohGraphSun::EditWorldMtx(RPGrpModel* pModel) {
    for (int i = 0; i < mViewNum; i++) {
        if (mpEntries[i].pSunModel != pModel) {
            continue;
        }

        nw4r::math::MTX34* pMtx =
            pModel->ReferWorldMtx(pModel->GetJointIndex("cone2"));

        f32 scale = mConeScale;
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < 3; k++) {
                pMtx->m[k][j] *= scale;
            }
        }
    }
}
