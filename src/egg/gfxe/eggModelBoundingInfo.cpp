// The order of the assert strings of these headers depends on this order
#include <egg/gfxe/eggModelBoundingInfo.h>

#include <egg/gfxe/eggModelEx.h>

#include <egg/gfxe.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <algorithm>

namespace EGG {

// NOTE: Only the strings of these asserts are left of a removed function.
DECOMP_FORCEACTIVE(eggModelBoundingInfo_cpp,
                  "eggModelBoundingInfo.cpp",
                  "pAABB",
                  "min",
                  "max");

ModelBoundingInfo::ModelBoundingInfo(u32 flags, ModelEx* pMdl)
    : m_pMdl(pMdl), unk4(1.0f), m_pAABB(NULL), m_pSphere(NULL) {

#line 148
    EGG_ASSERT(m_pMdl);
    EGG_ASSERT(m_pMdl->getNumShape() > 0);

    m_pMdl->attachBoundingInfo(this);
    m_pBV = createShape<AABBShape>(true);

    for (u16 i = 0; i < m_pMdl->getNumShape(); i++) {
        AABBShape box;
        pMdl->getShapeMinMax(i, &box.min, &box.max, i == 0);

        if (box.min.x > box.max.x) {
            std::swap(box.min.x, box.max.x);
        }

        if (box.min.y > box.max.y) {
            std::swap(box.min.y, box.max.y);
        }

        if (box.min.z > box.max.z) {
            std::swap(box.min.z, box.max.z);
        }

        if (i != 0) {
            setAABB(m_pBV, box.min, box.max);
        } else {
            m_pBV->m_shape = box;
        }

        m_pBV->m_pShapeSet[i] = box;
    }

    if (flags & cBoundFlag_AABB) {
        m_pAABB = createShape<AABBShape>((flags & cBoundFlag_AABBSet) != 0);
    }

    if (flags & cBoundFlag_Sphere) {
        m_pSphere = createShape<SphereShape>((flags & cBoundFlag_SphereSet) != 0);
    }

    calc();
}

ModelBoundingInfo::~ModelBoundingInfo() {
    deleteShape(m_pBV);

    if (m_pAABB != NULL) {
        deleteShape(m_pAABB);
    }

    if (m_pSphere != NULL) {
        deleteShape(m_pSphere);
    }
}

// NOTE: The name is a guess. It finds the box around the corners of a box whose
// edges follow the base vectors.
inline void ModelBoundingInfo::rotateAABB(AABBShape* pOut,
                                          const AABBShape& rBox,
                                          const nw4r::math::VEC3** ppBases) {
    nw4r::math::VEC3 delta;
    nw4r::math::VEC3Sub(&delta, &rBox.max, &rBox.min);
    f32 size[3] = {
        nw4r::math::FAbs(nw4r::math::VEC3Dot(&delta, ppBases[0])),
        nw4r::math::FAbs(nw4r::math::VEC3Dot(&delta, ppBases[1])),
        nw4r::math::FAbs(nw4r::math::VEC3Dot(&delta, ppBases[2]))};
    *pOut = rBox;
    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 p;

        if (i < 6) {
            nw4r::math::VEC3Scale(&p, ppBases[i % 3],
                                  size[i % 3] * (i < 3 ? 1.0f : -1.0f));
            nw4r::math::VEC3Add(&p, i < 3 ? &rBox.min : &rBox.max, &p);
        } else {
            p.x = (i == 6 ? rBox.min : rBox.max).x;
            p.y = (i == 6 ? rBox.min : rBox.max).y;
            p.z = (i == 6 ? rBox.min : rBox.max).z;
        }

        if (p.x < pOut->min.x) {
            pOut->min.x = p.x;
        } else if (p.x > pOut->max.x) {
            pOut->max.x = p.x;
        }

        if (p.y < pOut->min.y) {
            pOut->min.y = p.y;
        } else if (p.y > pOut->max.y) {
            pOut->max.y = p.y;
        }

        if (p.z < pOut->min.z) {
            pOut->min.z = p.z;
        } else if (p.z > pOut->max.z) {
            pOut->max.z = p.z;
        }
    }
}

// 10 instructions differ (20 lines), only in the registers of the base pointers
// and of the leaf. The base array must point to const vectors, or the last loop
// loads the three base pointers in another order. Tried:
// other orders of the locals, a local for each pointer, the leaf through an
// inline getter, every parameter order of rotateAABB, a scale getter like
// ModelEx::getLocalMtx, and other ways to fill and pass the base array.
// Inlines that fill the base vectors, the base array or the scale change
// nothing. A loop over the three sizes, base pointers read in the order 1, 2, 0
// into locals, and storing the base vectors field by field are all worse.
void ModelBoundingInfo::calc() {
    nw4r::math::MTX34 mtx;
    m_pMdl->getLocalMtx(&mtx);

    nw4r::math::VEC3 bx(mtx._00, mtx._10, mtx._20);
    nw4r::math::VEC3 by(mtx._01, mtx._11, mtx._21);
    nw4r::math::VEC3 bz(mtx._02, mtx._12, mtx._22);
    const nw4r::math::VEC3* pBases[] = {&bx, &by, &bz};

    nw4r::math::VEC3 scale;
    nw4r::g3d::ScnLeaf* pScnLeaf = m_pMdl->getScnLeaf();

    if (pScnLeaf != NULL) {
        scale = pScnLeaf->GetScale();
    } else {
        scale.x = scale.y = scale.z = 1.0f;
    }

    mtx._00 *= scale.x;
    mtx._10 *= scale.x;
    mtx._20 *= scale.x;

    mtx._01 *= scale.y;
    mtx._11 *= scale.y;
    mtx._21 *= scale.y;

    mtx._02 *= scale.z;
    mtx._12 *= scale.z;
    mtx._22 *= scale.z;

    nw4r::math::VEC3 min;
    nw4r::math::VEC3Transform(&min, &mtx, &m_pBV->m_shape.min);

    nw4r::math::VEC3 max;
    nw4r::math::VEC3Transform(&max, &mtx, &m_pBV->m_shape.max);

    f32 adjust = unk4;
    if (1.0f != adjust) {
        nw4r::math::VEC3 offset(0.5f * (adjust - 1.0f) * (max.x - min.x),
                              0.5f * (adjust - 1.0f) * (max.y - min.y),
                              0.5f * (adjust - 1.0f) * (max.z - min.z));

        min.x -= offset.x;
        min.y -= offset.y;
        min.z -= offset.z;

        max.x += offset.x;
        max.y += offset.y;
        max.z += offset.z;
    }

    nw4r::math::VEC3 setMin[255];
    nw4r::math::VEC3 setMax[255];

    if ((m_pAABB != NULL && m_pAABB->m_pShapeSet != NULL) ||
        (m_pSphere != NULL && m_pSphere->m_pShapeSet)) {

        for (u16 i = 0; i < m_pMdl->getNumShape(); i++) {
            nw4r::math::VEC3Transform(&setMin[i], &mtx,
                                      &m_pBV->m_pShapeSet[i].min);

            nw4r::math::VEC3Transform(&setMax[i], &mtx,
                                      &m_pBV->m_pShapeSet[i].max);

            if (1.0f != unk4) {
                f32 sc = 0.5f * (unk4 - 1.0f);
                nw4r::math::VEC3 offset(sc * (setMax[i].x - setMin[i].x),
                                      sc * (setMax[i].y - setMin[i].y),
                                      sc * (setMax[i].z - setMin[i].z));

                setMin[i].x -= offset.x;
                setMin[i].y -= offset.y;
                setMin[i].z -= offset.z;

                setMax[i].x += offset.x;
                setMax[i].y += offset.y;
                setMax[i].z += offset.z;
            }
        }
    }

    if (m_pAABB != NULL) {
        AABBShape* pShape = &m_pAABB->m_shape;
        AABBShape box;
        box.min = min;
        box.max = max;
        rotateAABB(pShape, box, pBases);

        if (m_pAABB->m_pShapeSet != NULL) {
            for (u16 i = 0; i < m_pMdl->getNumShape(); i++) {
                AABBShape setBox;
                setBox.min = setMin[i];
                setBox.max = setMax[i];
                rotateAABB(&m_pAABB->m_pShapeSet[i], setBox, pBases);
            }
        }
    }

    if (m_pSphere != NULL) {
        setSphere(&m_pSphere->m_shape, min, max);

        if (m_pSphere->m_pShapeSet != NULL) {
            for (u16 i = 0; i < m_pMdl->getNumShape(); i++) {
                setSphere(&m_pSphere->m_pShapeSet[i], setMin[i], setMax[i]);
            }
        }
    }
}

} // namespace EGG
