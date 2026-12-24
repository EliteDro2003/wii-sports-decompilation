#ifndef RP_SPORTS_BOW_FIELD_H
#define RP_SPORTS_BOW_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>

//! @addtogroup rp_bow
//! @{

//! One model of the alley. The name and the Draw function are guesses: every
//! use reads the model pointer again through the address of its slot.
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

class RPBowField : public RPBowDebugObject {
public:
    virtual ~RPBowField();
    //! Lane models of the four slots: [0] normal, [1] for the current slot
    RPBowFieldModel mSlotModels[2][4];  // offset 0x4, size 0x20
    //! [0] Regular alley lanes, [1] Power Throws room (whole room, no culling),
    //! [2] static pins outside of the active lanes, [3] lounge area
    RPBowFieldModel mModels[4];         // offset 0x24, size 0x10
    //! Power Throws bumpers: [side][0] model, [side][1] reflection.
    //! Side 0 is drawn at -mBumperPosition (taken as left), side 1 at +mBumperPosition
    RPBowFieldModel mBumperModels[2][2]; // offset 0x34, size 0x10
    u32 mSceneFlags;                    // offset 0x44, size 0x4
    u32 mCurrentSlotIndex;              // offset 0x48, size 0x4
    f32 mBumperPosition;                // offset 0x4C, size 0x4

    void setModels(RPGrpModel* laneModel, RPGrpModel* powerThrowsRoomModel, RPGrpModel* staticPinsModel, RPGrpModel* loungeModel, RPGrpModel* leftBumperModel, RPGrpModel* rightBumperModel, RPGrpModel* leftBumperReflModel, RPGrpModel* rightBumperReflModel);
    void setModelSlot(int index, RPGrpModel* model, RPGrpModel* altModel) ;
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

//! @}

#endif
