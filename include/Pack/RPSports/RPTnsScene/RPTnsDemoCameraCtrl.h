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
 * @brief Lets the players move the camera during demos and replays
 *
 * @details A or B turns the control on and off, and the D-pad moves
 * RPTnsCameraDemo on its arc around the court.
 */
class RPTnsDemoCameraCtrl : public RPTnsObjBase {
public:
    enum { cChannelNum = 4 };

    enum EFlag {
        EFlag_Demo = 1 << 0,    //!< A demo is playing
        EFlag_Control = 1 << 1, //!< The players may move the camera
        EFlag_Active = 1 << 2,  //!< The demo camera is the current one
    };

    /**
     * @brief Input from one controller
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

    /**
     * @brief Sets whether a demo is playing
     */
    void SetDemo(BOOL isDemo);
    /**
     * @brief Sets whether the players may move the camera
     */
    void SetControl(BOOL isEnable);

    /**
     * @brief Moves the demo camera with the D-pad
     */
    void Move(const EGG::CoreController* pController);

private:
    Channel* mpChannels[cChannelNum]; // at 0x8
    u32 mFlags;                       // at 0x18, see EFlag
    f32 mYaw;                         // at 0x1C, in degrees
    f32 mPitch;                       // at 0x20, in degrees
    f32 mYawSpeed;                    // at 0x24
    f32 mPitchSpeed;                  // at 0x28
};

//! @}

#endif
