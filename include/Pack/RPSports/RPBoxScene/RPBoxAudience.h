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
 * @details Owned by RPBoxObjManager. The spectators are flat. Their texture is
 * a screen full of Mii icons, drawn and captured in RPBoxMain::EMode_None. The
 * icons have two sizes, for the near and the far rows (guess).
 *
 * In a match, hits, blocks and knockdowns raise the excitement, which falls
 * again over time. It chooses the animation and the volume of the cheering.
 */
class RPBoxAudience : public RP_DEBUG_STUB_6 {
public:
    RPBoxAudience();
    virtual ~RPBoxAudience(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void CalcPhysics();  // at 0x1C
    virtual void Entry();        // at 0x20
    virtual void Exit();         // at 0x24

    void UserDraw();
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
    //! Number of Miis in the database, the icons take them in order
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
    s16 mBooTimer;                    // at 0x2A8, frames to a boo, -1 for off
    u16 mVoiceTimer;                  // at 0x2AA, frames until the next cheer
    u16 mIconSizes[EGroup_Max];       // at 0x2AC, in pixels
    f32 mSoundLevel;                  // at 0x2B0, excitement for the sound
    f32 mVolume;                      // at 0x2B4, follows mSoundLevel
    f32 mAnmLevel;                    // at 0x2B8, excitement for the animation
    f32 mAnmBurst;                    // at 0x2BC, falls faster than mAnmLevel
    f32 mExcitement;                  // at 0x2C0, follows mAnmLevel + mAnmBurst
    f32 mFrame;                       // at 0x2C4, of the animation
    int mAnm;                         // at 0x2C8, animation that plays now
    RPBoxStateMgr<EAnm> mStateMgr;    // at 0x2CC
};

//! @}

#endif
