#ifndef RP_SPORTS_GOL_CLUB_MANAGER_H
#define RP_SPORTS_GOL_CLUB_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolClub.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolBall;
class RPGolModel;
class RPGolRumble;
class RPGolSound;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the clubs
 * @details All players share one club of each type. The manager selects the
 * first club of each shot, and starts the sounds, the rumble and the effects of
 * a swing.
 *
 * It also helps the player. While the player can aim, CalcSearch simulates a
 * shot with each of POWER_NUM powers, and finds the one that ends closest to
 * the cup. AssistPower then moves the power of a swing toward it.
 */
class RPGolClubManager : public RPGolDebugObject {
public:
    /**
     * @brief Club number
     */
    enum EClub {
        EClub_WD, //!< Wood
        EClub_IR, //!< Iron
        EClub_SW, //!< Sand wedge
        EClub_PT, //!< Putter

        EClub_Max
    };

    //! Shot powers of the search. POWER_MAX is a full shot
    enum { POWER_MAX = 256, POWER_NUM = POWER_MAX + 1 };
    //! Extra values at both ends of mErrors, for the smoothing
    enum { PADDING_NUM = 5 };

    //! Rumble patterns (mpRumbles)
    enum ERumble {
        ERumble_WD,
        ERumble_Fairway, //!< Iron and sand wedge, also on all other ground
        ERumble_Rough,   //!< Iron and sand wedge
        ERumble_Bunker,  //!< Iron and sand wedge
        ERumble_PT0,     //!< Putter, impact power up to 25%
        ERumble_PT25,
        ERumble_PT50,
        ERumble_PT75,
        ERumble_Over, //!< Power above the limit
        ERumble_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolClubManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void SetupShot();

    void ChangeClub(BOOL next);

    static f32 GetClubDistance();
    static RPGolModel* GetModel(BOOL next);
    void SetDrawGroup(int group);

    void SetSoundPosition(const RPGolVec3& rPos);
    void StartSwingSound(f32 power, u16 attr);
    void StartShotEffect(f32 power, u16 attr, BOOL noSwing, BOOL noEffect);
    void StartOverRumble();

    void CalcSearch();
    void ResetSearch();

    f32 ToShotPower(f32 power, u16 attr);
    f32 AssistPower(f32 power, u16 attr);
    f32 GetBestSwingPower(u16 attr);
    static f32 GetPowerLimit();

    int GetClubType() const {
        return mClub;
    }
    RPGolClub* GetClub() const {
        return mpClubs[mClub];
    }

private:
    //! No power in the search tables, or a search that has not started
    enum { INDEX_NONE = -9999 };

private:
    virtual ~RPGolClubManager(); // at 0x8

    RPGolClubManager();

    void InitOrder();
    BOOL StepSearch();
    void StartSearch();

    static int GetRangeIndex(f32 t, f32 start, f32 end);
    static f32 GetRangeRate();
    static void UpdateRange(int start, int end, int* pBest, int* pBestLen);

    void UpdateLayout();

    RPGolSound* mpSound;                       // at 0x4
    RPSysEffect* mpHoleEffect;                 // at 0x8, divot in the rough
    RPGolClub* mpClubs[EClub_Max];             // at 0xC
    int mClub;                                 // at 0x1C, see EClub
    RPGolRumble* mpRumbles;                    // at 0x20, see ERumble

    /**
     * @name Search for the best power
     * @details The index of the tables is the shot power, from 0 to POWER_MAX.
     * An error is the distance to the cup in units of the course, with extra
     * for a bad place.
     */
    /**@{*/
    //! Errors of the simulated powers only
    f32 mSimErrors[POWER_NUM]; // at 0x24
    //! mErrors without the padding
    f32* mpErrors; // at 0x428
    //! Weighted means of mErrors, but errors of zero stay
    f32 mSmoothed[POWER_NUM]; // at 0x42C
    //! Errors of all powers, interpolated between the simulated ones
    f32 mErrors[POWER_NUM + PADDING_NUM * 2]; // at 0x830
    //! Powers in the order of the search
    int mOrder[POWER_NUM]; // at 0xC5C
    //! Closest lower power that comes earlier in the search, or INDEX_NONE if
    //! there is no gap to fill
    int mPrev[POWER_NUM]; // at 0x1060
    //! Same for the closest higher power
    int mNext[POWER_NUM];  // at 0x1464
    int mProgress;         // at 0x1868, index in mOrder, or INDEX_NONE
    f32 mMinError;         // at 0x186C, smallest value of mSmoothed
    int mBestIndex;        // at 0x1870, best shot power so far
    RPGolBall* mpSimBall;  // at 0x1874
    /**@}*/

    static RPGolClubManager* spInstance;
};

//! @}

#endif
