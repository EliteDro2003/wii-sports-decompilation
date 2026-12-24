#include <Pack/RPSports/RPBowScene/RPBowField.h>

// External table used by the priority loop (defined elsewhere)
extern const f32 gLaneXOffsets[];

/**
 * @brief Destructor
 */
RPBowField::~RPBowField() {}

/**
 * @brief Sets the primary models for the alley scene
 *
 * @param pLaneModel Regular alley Lanes model
 * @param pPowerThrowsRoomModel Power Throws area model (entire room, no culling)
 * @param pStaticPinsModel Regular alley static pins model (outside of the 7 active lanes)
 * @param pLoungeModel Regular alley lounge area model
 * @param pLeftBumperModel Left Power Throws bumper
 * @param pRightBumperModel Right Power Throws bumper
 * @param pLeftBumperReflModel Left Power Throws bumper reflection
 * @param pRightBumperReflModel Right Power Throws bumper reflection
 */
void RPBowField::setModels(RPGrpModel* pLaneModel, RPGrpModel* pPowerThrowsRoomModel, RPGrpModel* pStaticPinsModel, RPGrpModel* pLoungeModel, RPGrpModel* pLeftBumperModel, RPGrpModel* pRightBumperModel, RPGrpModel* pLeftBumperReflModel, RPGrpModel* pRightBumperReflModel) {
    mModels[0].mpModel = pLaneModel;
    mModels[1].mpModel = pPowerThrowsRoomModel;
    mModels[2].mpModel = pStaticPinsModel;
    mModels[3].mpModel = pLoungeModel;
    mBumperModels[0][0].mpModel = pLeftBumperModel;
    mBumperModels[1][0].mpModel = pRightBumperModel;
    mBumperModels[0][1].mpModel = pLeftBumperReflModel;
    mBumperModels[1][1].mpModel = pRightBumperReflModel;
}

/**
 * @brief Sets a specific model slot for rendering
 *
 * @param index Slot index
 * @param pModel Main model
 * @param pAltModel Model for when the slot is the current one
 */
void RPBowField::setModelSlot(int index, RPGrpModel* pModel, RPGrpModel* pAltModel) {
    mSlotModels[0][index].mpModel = pModel;
    mSlotModels[1][index].mpModel = pAltModel;
}

/**
 * @brief Resets scene variables to default
 */
void RPBowField::Reset() {
    mSceneFlags = 1;
    mCurrentSlotIndex = 0;
    mBumperPosition = 0.0f;
}

/**
 * @brief Draws the models of the alley
 */
void RPBowField::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx.mtx);

    // One flag bit for each of the four main models
    for (int i = 0; i < 4; i++) {
        if (mSceneFlags & (1 << i)) {
            mModels[i].Draw(mtx);
        }
    }

    // The four lane slots. The current slot uses its second model
    if (mSceneFlags & 1) {
        for (int i = 0; i < 4; i++) {
            int set = i == mCurrentSlotIndex;
            mtx.m[0][3] = gLaneXOffsets[i];
            mSlotModels[set][i].Draw(mtx);
        }
    }

    // The Power Throws bumpers, each with its reflection
    if (mSceneFlags & 2) {
        for (int i = 0; i < 2; i++) {
            mtx.m[0][3] = (i == 0) ? -mBumperPosition : mBumperPosition;
            mBumperModels[i][0].Draw(mtx);

            nw4r::math::MTX34 mirrorMtx = mtx;
            mirrorMtx.m[1][0] *= -1.0f;
            mirrorMtx.m[1][1] *= -1.0f;
            mirrorMtx.m[1][2] *= -1.0f;
            mirrorMtx.m[1][3] *= -1.0f;
            mBumperModels[i][1].Draw(mirrorMtx);
        }
    }
}

void RPBowField::Update() {}
