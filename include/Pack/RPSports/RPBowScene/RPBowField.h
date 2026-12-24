#ifndef RP_SPORTS_BOW_FIELD_H
#define RP_SPORTS_BOW_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief One model of the alley
 * @details The struct is a guess: every use reads the model pointer again
 * through the address of its slot.
 */
struct RPBowFieldModel {
    RPGrpModel* mpModel; // offset 0x0, size 0x4

    void Draw(const nw4r::math::MTX34& rMtx) {
        nw4r::g3d::ScnObj* pScnObj = mpModel->GetScnObj();
        if (pScnObj != NULL) {
            pScnObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
        }

        mpModel->UpdateFrame();
        mpModel->Calc();
        mpModel->Entry();
    }
};

/**
 * @brief The bowling alley: lanes, lounge, static pins and the room of Power
 * Throws
 * @details RPBowObjManager makes it and draws it every frame. The sequences
 * choose the parts to draw with mSceneFlags.
 */
class RPBowField : public RPBowDebugObject {
public:
    //! Bits of mSceneFlags. Bit i belongs to mModels[i]
    enum ESceneFlag {
        ESceneFlag_Lanes = 1 << 0,       // also draws the lane slots
        ESceneFlag_PowerThrows = 1 << 1, // also draws the bumpers
        ESceneFlag_StaticPins = 1 << 2,
        ESceneFlag_Lounge = 1 << 3
    };

    virtual ~RPBowField();

    //! Lane models of the four slots: [0] normal, [1] for the current slot
    RPBowFieldModel mSlotModels[2][4]; // offset 0x4, size 0x20
    //! [0] Regular alley lanes, [1] Power Throws room (whole room, no culling),
    //! [2] static pins outside of the active lanes, [3] lounge area
    RPBowFieldModel mModels[4]; // offset 0x24, size 0x10
    //! Power Throws bumpers: [side][0] model, [side][1] reflection.
    //! Side 0 is the left one, at -mBumperPosition
    RPBowFieldModel mBumperModels[2][2]; // offset 0x34, size 0x10
    u32 mSceneFlags;                     // offset 0x44, size 0x4, ESceneFlag
    //! Lane slot that uses its second model, -1 for none
    u32 mCurrentSlotIndex; // offset 0x48, size 0x4
    //! X of the right bumper: half the width of the Power Throws lane
    f32 mBumperPosition; // offset 0x4C, size 0x4

    void setModels(RPGrpModel* laneModel, RPGrpModel* powerThrowsRoomModel,
                   RPGrpModel* staticPinsModel, RPGrpModel* loungeModel,
                   RPGrpModel* leftBumperModel, RPGrpModel* rightBumperModel,
                   RPGrpModel* leftBumperReflModel,
                   RPGrpModel* rightBumperReflModel);
    void setModelSlot(int index, RPGrpModel* model, RPGrpModel* altModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

//! @}

#endif
