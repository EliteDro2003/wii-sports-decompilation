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
 * @brief Owner of the clubs of every player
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

    //! Shot powers of the prediction
    enum { POWER_MAX = 256, POWER_NUM = POWER_MAX + 1 };
    //! Extra distances at both ends of the table
    enum { PADDING_NUM = 5 };
    enum { RUMBLE_NUM = 9 };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolClubManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void SetupShot();

    /**
     * @brief Changes to the next or the previous club, if the ball is not on
     * the green
     */
    void ChangeClub(BOOL next);

    /**
     * @brief Gets the distance of the current club, in meters
     */
    static f32 GetClubDistance();
    /**
     * @brief Gets the model of the current or the next club
     */
    static RPGolModel* GetModel(BOOL next);
    void SetDrawGroup(int group);

    void SetSoundPosition(const RPGolVec3& rPos);
    /**
     * @brief Starts the sound of a swing without a ball
     */
    void StartPracticeSound(f32 power, u16 attr);
    /**
     * @brief Starts the sound, rumble and effects of a shot
     *
     * @param power Swing power
     * @param attr Ground attribute under the ball
     * @param noSwing Whether to skip the sound and rumble of the club
     * @param noEffect Whether to skip the effects
     */
    void StartShotEffect(f32 power, u16 attr, BOOL noSwing, BOOL noEffect);
    /**
     * @brief Starts the rumble of a swing with too much power
     */
    void StartOverRumble();

    /**
     * @brief Searches for the shot power that ends closest to the cup, over
     * many frames
     */
    void CalcSearch();
    void ResetSearch();

    /**
     * @brief Converts the swing power to the shot power
     */
    f32 ToShotPower(f32 power, u16 attr);
    /**
     * @brief Converts the swing power to the shot power, and moves it toward
     * the best power
     */
    f32 AssistPower(f32 power, u16 attr);
    /**
     * @brief Gets the swing power that ends closest to the cup
     */
    f32 GetBestSwingPower(u16 attr);
    /**
     * @brief Gets the power limit of the current club
     */
    static f32 GetPowerLimit();

    int GetClubType() const {
        return mClub;
    }
    RPGolClub* GetClub() const {
        return mpClubs[mClub];
    }

private:
    //! No power in the search tables
    enum { INDEX_NONE = -9999 };

private:
    virtual ~RPGolClubManager(); // at 0x8

    RPGolClubManager();

    /**
     * @brief Makes the order of the search, from coarse to fine
     */
    void InitOrder();
    /**
     * @brief Moves the simulated ball by one step
     *
     * @return Whether the ball stopped
     */
    BOOL StepSearch();
    /**
     * @brief Shoots the simulated ball with the next power
     */
    void StartSearch();

    /**
     * @brief Chooses a power inside a range of powers that end in the cup
     *
     * @param t Position in the range (0 to 1)
     */
    static int GetRangeIndex(f32 t, f32 start, f32 end);
    /**
     * @brief Gets the position in the range from the distance to the cup
     */
    static f32 GetRangeRate();
    /**
     * @brief Keeps the range of powers if it is the longest one so far
     * @note Guessed name. The function is only inlined
     */
    static void UpdateRange(int start, int end, int* pBest, int* pBestLen);

    /**
     * @brief Shows the ground of the shot in the layout
     */
    void UpdateLayout();

    RPGolSound* mpSound;                       // at 0x4
    RPSysEffect* mpHoleEffect;                 // at 0x8
    RPGolClub* mpClubs[EClub_Max];             // at 0xC
    int mClub;                                 // at 0x1C
    RPGolRumble* mpRumbles;                    // at 0x20, array
    f32 mDistances[POWER_NUM];                 // at 0x24
    f32* mpErrors;                             // at 0x428, skips the padding
    f32 mSmoothed[POWER_NUM];                  // at 0x42C
    f32 mErrors[POWER_NUM + PADDING_NUM * 2];  // at 0x830
    int mOrder[POWER_NUM];                     // at 0xC5C
    int mPrev[POWER_NUM];                      // at 0x1060
    int mNext[POWER_NUM];                      // at 0x1464
    int mProgress;                             // at 0x1868
    f32 mMinError;                             // at 0x186C
    int mBestIndex;                            // at 0x1870
    RPGolBall* mpSimBall;                      // at 0x1874

    static RPGolClubManager* spInstance;
};

//! @}

#endif
