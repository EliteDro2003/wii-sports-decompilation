#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <RPSports/RPSportsCommon/RPSportsKokeshiHead.h>

#include <egg/math.h>
#include <nw4r/g3d.h>
#include <nw4r/math.h>

/**
 * @brief Constructor
 *
 * @param pGenInfo Mii generation parameters
 */
RPSportsKokeshiHead::RPSportsKokeshiHead(const RPSysKokeshiGenInfo* pGenInfo)
    : RPSysKokeshi(pGenInfo),
      IRPSysHostIOSocket("Kokeshi Head"),
      mFlags(0) {}

/**
 * @brief Destructor
 */
RPSportsKokeshiHead::~RPSportsKokeshiHead() {}

/**
 * @brief Resets the transform to identity and unit scale
 */
void RPSportsKokeshiHead::Reset() {
    mFlags |= EFlag_Entry;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;
    PSMTXIdentity(mMtx);
}

/**
 * @brief Positions the models and queues them for drawing
 *
 * @param front Whether to use the front draw group
 */
void RPSportsKokeshiHead::Calc(bool front) {
    RPGrpModel* pBody = GetBodyModel();
    if (pBody->GetScnObj() != NULL) {
        pBody->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mMtx);
    }

    GetBodyModel()->SetBaseScale(mScale);
    GetBodyModel()->Calc();

    EGG::Matrix34f headMtx;
    GetHeadJointMtx(&headMtx);

    RPGrpModel* pFace = GetNigaoeModel();
    if (pFace->GetScnObj() != NULL) {
        pFace->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
    }

    GetNigaoeModel()->SetBaseScale(mScale);
    GetNigaoeModel()->Calc();

    if (front) {
        GetNigaoeModel()->SetDrawGroup(1);
        GetBodyModel()->SetDrawGroup(1);
    } else {
        GetNigaoeModel()->SetDrawGroup(0);
        GetBodyModel()->SetDrawGroup(0);
    }

    if (mFlags & EFlag_Entry) {
        GetNigaoeModel()->Entry();
        GetBodyModel()->Entry();
    }
}

/**
 * @brief Sets the body transform and model scale
 *
 * @param rMtx Body transform
 * @param rScale Model scale
 */
void RPSportsKokeshiHead::SetMtx(const EGG::Matrix34f& rMtx,
                              const nw4r::math::VEC3& rScale) {
    mMtx = rMtx;
    mScale = rScale;
}
