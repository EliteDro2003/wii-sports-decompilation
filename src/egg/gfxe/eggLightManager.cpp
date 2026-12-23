#include <egg/gfxe/eggLightManager.h>

#include <egg/gfxe/eggDrawGX.h>
#include <egg/gfxe/eggG3DUtility.h>
#include <egg/gfxe/eggLightObject.h>
#include <egg/gfxe/eggLightTextureManager.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>

namespace EGG {

template <> const char* IBinary<LightManager>::spExtension = "blight";

LightManager::LightManager(u32 lightNum, u32 ambientNum, u8 viewNum)
    : m_lightNum(lightNum),
      m_ambientNum(ambientNum),
      m_binLightNum(lightNum),
      m_binAmbientNum(ambientNum),
      m_ppLightSet(NULL),
      m_pAmbientSet(NULL),
      m_viewNum(viewNum),
      m_flags(0),
      m_pLightTextureManager(NULL),
      m_scn(NULL),
      m_lightSetRef(-1) {
#line 43
    EGG_ASSERT(lightNum > 0);
#line 44
    EGG_ASSERT(ambientNum > 0);

    m_pLightTextureManager = new LightTextureManager(this);
#line 47
    EGG_ASSERT(m_pLightTextureManager != NULL);

    m_pObjSet = new GXLightObj[m_viewNum][OBJ_MAX];
#line 50
    EGG_ASSERT(m_pObjSet != NULL);

    m_ppLightSet = new LightObject*[m_lightNum];
#line 53
    EGG_ASSERT(m_ppLightSet != NULL);

    m_pAmbientSet = new AmbientObject[m_ambientNum];
#line 56
    EGG_ASSERT(m_pAmbientSet != NULL);

    for (u16 i_light = 0; i_light < m_lightNum; i_light++) {
        m_ppLightSet[i_light] = new LightObject();
#line 61
        EGG_ASSERT(m_ppLightSet[i_light] != NULL);
        GetLightObj(i_light)->SetIndex(i_light);
    }

    Reset();
}

void LightManager::Reset() {
    for (u16 i = 0; i < GetNum(); i++) {
        LightObject* pLight = GetLightObj(i);
        pLight->Reset();

        if (i != 0) {
            pLight->SetEnable(false);
        }
    }

    for (u16 i = 0; i < GetAmbientNum(); i++) {
        GXColor color = {100, 100, 100, 255};
        m_pAmbientSet[i].color = color;
        m_pAmbientSet[i].pName = NULL;
    }

    m_baseColor = DrawGX::BLACK;
    m_currentView = 0;
    m_flags = 0;
}

// The linker strips this function because nothing calls it. Only the text of the
// asserts is known (it is in the string pool), so the name and the rest are
// guesses.
void LightManager::SetBinaryNum(u16 lightNum, u16 ambientNum) {
    EGG_ASSERT(lightNum <= GetNum());
    EGG_ASSERT(ambientNum <= GetAmbientNum());

    m_binLightNum = lightNum;
    m_binAmbientNum = ambientNum;
}

void LightManager::Calc(nw4r::g3d::ScnRoot* pScnRoot) {
    if (!(m_flags & cFlag_DoneCalc)) {
        for (int i = 0; i < GetNum(); i++) {
            GetLightObj(i)->Calc();
        }

        m_flags |= cFlag_DoneCalc;
        m_pLightTextureManager->frameReset();
    }

    if (pScnRoot != NULL) {
        CopyToG3D_World(pScnRoot);
    }
}

void LightManager::CalcView(const nw4r::math::MTX34& rViewMtx, u8 viewNo,
                            nw4r::g3d::ScnRoot* pScnRoot) {
#line 169
    EGG_ASSERT(viewNo < m_viewNum);

    m_flags |= cFlag_DoneCalcView;
    m_currentView = viewNo;

    GXLightObj* pObjSet = GetObjSet(viewNo);
    for (int i = 0; i < GetNum(); i++) {
        GetLightObj(i)->CalcView(rViewMtx);

        if (i < OBJ_MAX) {
            GetLightObj(i)->InitGX(&pObjSet[i]);
        }
    }

    DCFlushRange(pObjSet, sizeof(GXLightObj) * OBJ_MAX);

    if (pScnRoot != NULL) {
        nw4r::math::MTX34 inv;
        nw4r::math::MTX34Inv(&inv, &rViewMtx);
        CopyToG3D_View(pScnRoot, inv);
    }
}

void LightManager::SetChanAmbColor() const {
    GXSetChanAmbColor(GX_COLOR0A0, m_pAmbientSet[0].color);
    GXSetChanAmbColor(GX_COLOR1A1, DrawGX::BLACK);
}

void LightManager::LoadObjIndxGX() const {
    static const GXLightID LIGHT_IDS[OBJ_MAX] = {
        GX_LIGHT0, GX_LIGHT1, GX_LIGHT2, GX_LIGHT3,
        GX_LIGHT4, GX_LIGHT5, GX_LIGHT6, GX_LIGHT7,
    };

    GXSetArray(GX_LIGHT_ARRAY, m_pObjSet[m_currentView], sizeof(GXLightObj));

    for (int i = 0; i < OBJ_MAX; i++) {
        GXLoadLightObjIndx(i, LIGHT_IDS[i]);
    }
}

void LightManager::LoadLightSetGD(int idx, u32* pDiffColor, u32* pDiffAlpha,
                                  u32* pSpecColor, u32* pSpecAlpha,
                                  GXColor* pAmbColor) const {
    nw4r::g3d::AmbLightObj ambient;
    nw4r::g3d::G3DState::LoadLightSet(idx, pDiffColor, pDiffAlpha, pSpecColor,
                                      pSpecAlpha, &ambient);

    if (pAmbColor != NULL) {
        pAmbColor->r = ambient.r;
        pAmbColor->g = ambient.g;
        pAmbColor->b = ambient.b;
        pAmbColor->a = ambient.a;
    }
}

void LightManager::DoneDraw() {
    if ((m_flags & cFlag_DoneCalcView) && (m_flags & cFlag_DoneCalc)) {
        m_flags &= ~cFlag_LoadScnLight;
    }

    m_flags &= ~(cFlag_DoneCalcView | cFlag_DoneCalc);
}

// NOTE: The names of the two helpers are guesses.
static inline void SetColor(GXColor& rColor, u32 rgba) {
    rColor.r = rgba >> 24;
    rColor.g = rgba >> 16;
    rColor.b = rgba >> 8;
    rColor.a = rgba;
}

static inline u32 GetLightID(const nw4r::g3d::ResLightSet& set, u32 idx) {
    if (set.IsValid()) {
        const nw4r::g3d::ResLightSetData& r = set.ref();
        return r.lightId[idx];
    }

    return idx;
}

void LightManager::LoadScnLightInner(nw4r::g3d::ResAnmScn scn, f32 frame,
                                     int setRef) {
    if (!scn.IsValid()) {
        return;
    }

    m_scn = scn;
    m_lightSetRef = setRef;
    m_flags |= cFlag_LoadScnLight;

    nw4r::g3d::ResLightSet set(NULL);
    if (setRef != -1) {
        set = scn.GetResLightSetByRefNumber(setRef);
    }

    u32 ambientNum;
    int ambientId = -1;
    if (set.IsValid()) {
        ambientId = set.GetAmbLightID();
    }

    ambientNum = m_ambientNum;
    if (scn.GetResAnmAmbLightMaxRefNumber() < ambientNum) {
        ambientNum = scn.GetResAnmAmbLightMaxRefNumber();
    }

    for (u32 i = 0; i < ambientNum; i++) {
        if (ambientId != -1 && i != ambientId) {
            continue;
        }

        nw4r::g3d::ResAnmAmbLight ambient =
            m_scn.GetResAnmAmbLightByRefNumber(i);
        nw4r::g3d::AmbLightAnmResult result;

        if (!ambient.IsValid()) {
            result.flags = 0;
            result.color = 0xFFFFFFFF;
        } else {
            ambient.GetAnmResult(&result, frame);
            m_pAmbientSet[i].pName =
                ambient.ofs_to_ptr<char>(ambient.ref().name);
        }

        if (!(result.flags & nw4r::g3d::AmbLightAnmResult::FLAG_COLOR_ENABLE)) {
            result.color |= 0xFFFFFF00;
        }
        if (!(result.flags & nw4r::g3d::AmbLightAnmResult::FLAG_ALPHA_ENABLE)) {
            result.color |= 0x000000FF;
        }

        SetColor(m_pAmbientSet[i].color, result.color);
    }

    u32 lightNum = m_lightNum;
    if (scn.GetResAnmLightMaxRefNumber() <= lightNum) {
        lightNum = scn.GetResAnmLightMaxRefNumber();
    }
    if (set.IsValid()) {
        lightNum = set.GetNumLight();
    }

    for (u32 i = 0; i < lightNum; i++) {
        u32 id = GetLightID(set, i);
        m_ppLightSet[id]->SetEnable(false);
    }

    for (u32 i = 0; i < lightNum; i++) {
        nw4r::g3d::ResAnmLight light = m_scn.GetResAnmLightByRefNumber(i);

        if (light.IsValid()) {
            u32 id = GetLightID(set, i);
            LightObject* pLight = m_ppLightSet[id];

            if (!pLight->IsEnable()) {
                pLight->CopyFromG3D(light, frame);
            }
        }
    }
}

// Only registers differ: the two offsets of the ambient loop are swapped.
// Only registers differ: the two offsets of the ambient loop are swapped.
// Tried: references and values for both sides, a copy helper, a local for each
// array, and other types of the counter.
void LightManager::CopyToG3D_World(nw4r::g3d::ScnRoot* pScnRoot) const {
#line 424
    EGG_ASSERT(pScnRoot != NULL);

    nw4r::g3d::LightSetting& l = pScnRoot->GetLightSetting();
#line 428
    EGG_ASSERT(l.GetNumLightObj() >= GetNum());
#line 429
    EGG_ASSERT(l.GetNumLightSet() >= GetAmbientNum());

    if (m_flags & cFlag_LoadScnLight) {
        bool is_success = G3DUtility::setUpLightSet(l, m_scn, m_lightSetRef);
#line 435
        EGG_ASSERT(is_success);
    }

    for (int i = 0; i < GetAmbientNum(); i++) {
        reinterpret_cast<u32&>(l.GetAmbLightObjArray()[i]) =
            reinterpret_cast<const u32&>(m_pAmbientSet[i].color);
    }

    for (int i = 0; i < GetNum(); i++) {
        m_ppLightSet[i]->CopyToG3D_World(l.GetLightObjArray()[i]);
    }
}

void LightManager::CopyToG3D_View(nw4r::g3d::ScnRoot* pScnRoot,
                                  const nw4r::math::MTX34& rInvViewMtx) const {
#line 459
    EGG_ASSERT(pScnRoot != NULL);

    nw4r::g3d::LightSetting& l = pScnRoot->GetLightSetting();

    for (int i = 0; i < GetNum(); i++) {
        m_ppLightSet[i]->CopyToG3D_View(l.GetLightObjArray()[i], rInvViewMtx);
    }
}

const char* LightManager::GetBinaryType() const {
    return "LGHT";
}

// NOTE: The names of the two older formats are guesses.
struct BinV0 {
    IBinary<LightManager>::BinHeader header;
    u16 lightNum; // at 0x10
    u8 PADDING_0x12[0x14 - 0x12];
    GXColor ambient[2]; // at 0x14
    u8 PADDING_0x1C[0x30 - 0x1C];
    LightObject::Bin lights[1]; // at 0x30
};

struct BinDataV1 {
    u16 lightNum; // at 0x10
    u8 PADDING_0x12[0x14 - 0x12];
    GXColor ambient[8]; // at 0x14
    GXColor baseColor;  // at 0x34
    u8 PADDING_0x38[0x48 - 0x38];
    LightObject::Bin lights[1]; // at 0x48
};

// NOTE: The name is a guess.
static inline u16 Min(const u16& a, const u16& b) {
    return a >= b ? static_cast<u32>(b) : static_cast<u32>(a);
}

// Only registers differ: the light count and the light array are swapped in the
// formats 0 and 2. Tried: order and place of the declarations, a const or u32
// count, and no local for the light array.
void LightManager::SetBinaryInner(const Bin& rBin) {
    switch (rBin.header.version) {
    case 0: {
        const BinV0* pData = reinterpret_cast<const BinV0*>(&rBin);
        u16 lightNum = Min(pData->lightNum, GetNum());

        m_pAmbientSet[0].color = pData->ambient[0];
        m_pAmbientSet[1].color = pData->ambient[1];
        m_baseColor = DrawGX::BLACK;

        const LightObject::Bin* pLights = pData->lights;
        for (u16 i = 0; i < lightNum; i++) {
            GetLightObj(i)->SetBinary(&pLights[i]);
        }
        break;
    }

    case 1: {
        u16 ambientNum;
        const BinDataV1* pData = reinterpret_cast<const BinDataV1*>(&rBin.data);
        u16 lightNum = Min(pData->lightNum, GetNum());
        ambientNum = GetAmbientNum() > 8 ? 8 : GetAmbientNum();

        for (int i = 0; i < ambientNum; i++) {
            m_pAmbientSet[i].color = pData->ambient[i];
        }
        m_baseColor = pData->baseColor;

        const LightObject::Bin* pLights = pData->lights;
        for (u16 i = 0; i < lightNum; i++) {
            GetLightObj(i)->SetBinary(&pLights[i]);
        }
        break;
    }

    case 2: {
        const BinData* pData = &rBin.data;
        u16 lightNum = Min(pData->lightNum, m_binLightNum);
        u16 ambientNum = Min(pData->ambientNum, m_binAmbientNum);

        m_baseColor = pData->baseColor;

        const LightObject::Bin* pLights = pData->lights;
        for (u16 i = 0; i < lightNum; i++) {
            GetLightObj(i)->SetBinary(&pLights[i]);
        }

        const BinData::Ambient* pAmbients =
            reinterpret_cast<const BinData::Ambient*>(
                &pLights[pData->lightNum]);
        for (u16 i = 0; i < ambientNum; i++) {
            m_pAmbientSet[i].color = pAmbients[i].color;
        }
        break;
    }
    }
}

void LightManager::GetBinaryInner(Bin* pBin) const {
    u16 lightNum = m_binLightNum;
    u16 ambientNum = m_binAmbientNum;

    pBin->data.lightNum = lightNum;
    pBin->data.ambientNum = ambientNum;

    LightObject::Bin* pLights = pBin->data.lights;
    for (u16 i = 0; i < lightNum; i++) {
        GetLightObj(i)->GetBinary(&pLights[i]);
    }

    BinData::Ambient* pAmbients =
        reinterpret_cast<BinData::Ambient*>(&pLights[lightNum]);
    for (u16 i = 0; i < ambientNum; i++) {
        pAmbients[i].color = m_pAmbientSet[i].color;
        pAmbients[i].PADDING_0x4[3] = 0;
        pAmbients[i].PADDING_0x4[2] = 0;
        pAmbients[i].PADDING_0x4[1] = 0;
        pAmbients[i].PADDING_0x4[0] = 0;
    }

    pBin->data.baseColor = m_baseColor;
}

} // namespace EGG
