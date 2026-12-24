#ifndef RP_SPORTS_BOX_AUDIENCE_H
#define RP_SPORTS_BOX_AUDIENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPGrpCaptureTexture;
class RPGrpModel;
class RPSysKokeshiIcon;
class RPSysMiddleDB;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Spectators around the ring
 * @details The spectators are flat. Their texture is a screen full of Mii
 * icons, which is drawn and captured once. The icons have two sizes, for the
 * near and the far rows.
 */
class RPBoxAudience : public RP_DEBUG_STUB_6 {
public:
    RPBoxAudience();
    virtual ~RPBoxAudience(); // at 0x8

    /**
     * @brief Creates the icons and the texture
     */
    virtual void VF_0xC(); // at 0xC
    /**
     * @brief Loads the models and the icons
     */
    virtual void VF_0x10(); // at 0x10
    /**
     * @brief Chooses the model and starts over
     */
    virtual void VF_0x14(); // at 0x14
    /**
     * @brief Clears the timers of the voices
     */
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    /**
     * @brief Updates the excitement, the animation and the sound
     */
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Hides the spectators in the view that does not show them
     */
    void UserDraw();
    /**
     * @brief Draws the texture of the spectators
     */
    void UserDrawDemo();

private:
    /**
     * @brief Models, by the size of the audience
     */
    enum EModel {
        EModel_Small,
        EModel_Medium,
        EModel_Large,

        EModel_Max
    };

    /**
     * @brief Animations, also the states
     */
    enum EAnm {
        EAnm_Calm,
        EAnm_Excited,
        EAnm_Wild,

        EAnm_Max
    };

    /**
     * @brief Sizes of the icons
     */
    enum EGroup {
        EGroup_Large,
        EGroup_Small,

        EGroup_Max
    };

    //! Number of icons in EGroup_Large
    static const int LARGE_ICON_MAX = 16;
    //! Number of icons in EGroup_Small
    static const int SMALL_ICON_MAX = 64;
    //! Number of Miis that the icons choose from
    static const int MII_MAX = 84;

    /**
     * @brief Icons of one Mii
     */
    struct Icon {
        RPSysKokeshiIcon* pFront; // at 0x0
        RPSysKokeshiIcon* pBack;  // at 0x4
    };

private:
    RPSysMiddleDB* mpMiddleDB;        // at 0x10
    RPGrpCaptureTexture* mpTexture;   // at 0x14
    RPGrpModel* mpModels[EModel_Max]; // at 0x18
    Icon mLargeIcons[LARGE_ICON_MAX]; // at 0x24
    Icon mSmallIcons[SMALL_ICON_MAX]; // at 0xA4
    int mModel;                       // at 0x2A4
    s16 mBooTimer;                    // at 0x2A8, -1: off
    u16 mVoiceTimer;                  // at 0x2AA
    u16 mIconSizes[EGroup_Max];       // at 0x2AC, in pixels
    f32 mSoundLevel;                       // at 0x2B0, excitement for the sound
    f32 mVolume;                      // at 0x2B4, follows mSoundLevel
    f32 mAnmLevel;                       // at 0x2B8, excitement for the animation
    f32 mAnmBurst;                       // at 0x2BC, short part of mAnmLevel
    f32 mExcitement;                  // at 0x2C0, follows mAnmLevel + mAnmBurst
    f32 mFrame;                       // at 0x2C4, of the animation
    int mAnm;                         // at 0x2C8
    RPBoxStateMgr<EAnm> mStateMgr;    // at 0x2CC
};

//! @}

#endif
