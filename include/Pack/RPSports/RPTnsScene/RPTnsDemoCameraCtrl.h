#ifndef RP_SPORTS_TNS_DEMO_CAMERA_CTRL_H
#define RP_SPORTS_TNS_DEMO_CAMERA_CTRL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
namespace EGG {
class CoreController;
}

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Lets the players move the camera in a match of four CPU characters
 *
 * @details RPTnsObjManager has one in a match. Two flags decide whether it does
 * something: EFlag_Demo marks a match without players, and EFlag_Control is set
 * from before the serve to the end of each point.
 *
 * While both are set, any controller can turn on RPTnsCameraDemo with the
 * D-pad, A or B. The D-pad moves it on its arc around the court. A or B goes back to
 * the normal camera.
 *
 * EFlag_Active stays set at the end of a point, so the demo camera comes back
 * after the replay.
 */
class RPTnsDemoCameraCtrl : public RPTnsObjBase {
public:
    enum { cChannelNum = 4 };

    enum EFlag {
        EFlag_Demo = 1 << 0,    //!< Only CPUs play in this match
        EFlag_Control = 1 << 1, //!< The camera may be moved now
        EFlag_Active = 1 << 2,  //!< The demo camera is turned on
    };

    /**
     * @brief One of the controllers that can move the camera
     */
    class Channel {
    public:
        Channel(int channel, RPTnsDemoCameraCtrl* pParent)
            : mChannel(channel), mpParent(pParent) {}

        void Calc();

    private:
        int mChannel;                  // at 0x0
        RPTnsDemoCameraCtrl* mpParent; // at 0x4
    };

public:
    RPTnsDemoCameraCtrl();
    virtual ~RPTnsDemoCameraCtrl(); // at 0x8

    virtual void OnReset(); // at 0xC
    virtual void Calc();    // at 0x1C

    void SetDemo(BOOL isDemo);
    void SetControl(BOOL isEnable);

    void Move(const EGG::CoreController* pController);

private:
    Channel* mpChannels[cChannelNum]; // at 0x8
    u32 mFlags;                       // at 0x18, see EFlag
    f32 mYaw;                         // at 0x1C, RPTnsCameraDemo::mArcYaw
    f32 mPitch;                       // at 0x20, RPTnsCameraDemo::mArcPitch
    f32 mYawSpeed;                    // at 0x24, see SPEED_MAX
    f32 mPitchSpeed;                  // at 0x28, see SPEED_MAX
};

//! @}

#endif
