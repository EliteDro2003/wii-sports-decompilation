#ifndef RP_SPORTS_GOL_CONFIG_H
#define RP_SPORTS_GOL_CONFIG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPSportsStaticMem;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Mode, course, wind and scores of the current game
 * @details RPGolMain creates one at the start of the scene, and each hole loads
 * the scene again. So RPSportsStaticMem keeps the scores and the next hole, and
 * the wind is static.
 *
 * A "hole" is an index in the table of holes. The index "in the mode" counts
 * from the first hole of the mode instead.
 */
class RPGolConfig : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolConfig* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Game mode
     */
    enum EMode {
        EMode_1 = 1, //!< Never set, RPGolDrawManager tests for it
        EMode_Debug, //!< For an unknown menu selection (RPGolSequenceDebug)
        EMode_TrainingOnepat,   //!< Putting training
        EMode_TrainingNearpin,  //!< Hitting the green training
        EMode_TrainingTarget,   //!< Target practice
        EMode_PhysicalOnepat,   //!< Putting fitness test
        EMode_PhysicalNearpin,  //!< Hitting the green fitness test
        EMode_PhysicalTarget,   //!< Target fitness test
        EMode_NineHoles,        //!< Holes 1-9
        EMode_Beginner,         //!< Holes 1-3
        EMode_Intermediate,     //!< Holes 4-6
        EMode_Expert,           //!< Holes 7-9
    };

    enum { HOLE_NUM = 9, PLAYER_NUM = 4 };
    //! Limits of the pin and tee tables of the training modes
    enum { PIN_NUM = 16, TEE_NUM = 32, LEVEL_NUM = 11 };

    void LoadResource();
    void Reset();

    void GetWind(int* pDir, int* pSpeed);
    BOOL NextHole();

    /**
     * @name Pins and tees of the course
     * @details A course can have several pins. Every pin has its own tees. The
     * training modes sort the tees into levels.
     */
    /**@{*/
    void SelectRandomPin();
    void SelectPinTee(int pin, int tee);
    void GetRandomPinTee(int level, int* pPin, int* pTee);
    void AddTee(int idx, int tee, int level, BOOL single);
    void SetPin(int idx, int pin);

    int GetPinIndex() const {
        return mPinIndex;
    }
    int GetTeeIndex() const {
        return mTeeIndex;
    }
    int GetCommonTee() const {
        return mCommonTee;
    }
    // The numbers below are those of the course data
    int GetCurrentPin() const {
        return mPins[mPinIndex];
    }
    int GetCurrentTee() const {
        return mTees[mPinIndex][mTeeIndex];
    }
    int GetCurrentTeeLevel() const {
        return mTeeLevels[mPinIndex][mTeeIndex];
    }
    /**@}*/

    BOOL IsOnepat() const {
        return mMode == EMode_TrainingOnepat || mMode == EMode_PhysicalOnepat;
    }
    BOOL IsNearpin() const {
        return mMode == EMode_TrainingNearpin || mMode == EMode_PhysicalNearpin;
    }
    BOOL IsTarget() const {
        return mMode == EMode_TrainingTarget || mMode == EMode_PhysicalTarget;
    }
    int GetMode() const {
        return mMode;
    }
    int GetHole() const {
        return mHole;
    }
    /**
     * @brief Gets one of the unknown settings, which are all zero
     */
    int GetUnkAC(int i) const {
        return unkAC[i];
    }

    static BOOL IsTexProjectionEnabled();

    static BOOL IsTraining();
    static const char* GetCourseName();
    static int GetPar(int hole);
    static int GetCurrentPar();
    static int GetHoleNo();
    static int GetHoleNum();

    static int GetHole(int idx);
    static int GetHoleIndex();
    static bool IsFirstHole();

    static int GetScore(int idx, int player);
    static int GetParScore(int idx, int player);
    static int GetTotalParScore(int player, BOOL current);

    /**
     * @name Course map
     */
    /**@{*/
    static void OffsetMapPos(RPGolVec3* pPos);
    static void OffsetMapScale(f32* pScale);
    static const RPGolVec3& GetMapTarget();
    /**@}*/

    /**
     * @name Field type of the current hole
     */
    /**@{*/
    static BOOL IsRiverField();
    static BOOL IsSeaField();
    static BOOL IsSky2Field();
    /**@}*/

    static bool IsHideInfo();

private:
    virtual ~RPGolConfig(); // at 0x8

    RPGolConfig();

    enum { HOLE_NONE = 15 };

    static int GetFirstHole();
    static int FindHole(const char* pName);

    void Setup();
    void SetupStroke();
    void SetupTraining();
    void SetupPhysical();
    void SetupWind();
    void SaveScore();
    void LoadScore(const RPSportsStaticMem* pStaticMem);

    int mScores[HOLE_NUM][PLAYER_NUM]; // at 0x4, strokes
    int mMode;                         // at 0x94
    int mHole;                         // at 0x98
    bool unk9C;                        // at 0x9C, never read
    bool unk9D;                        // at 0x9D, never read
    int unkA0;                         // at 0xA0, never read
    int unkA4;                         // at 0xA4, never read
    int unkA8;                         // at 0xA8, never read
    //! Always zero. RPGolFieldManager and RPGolTree hide the trees, their
    //! shadows or the sky for some other values of the third one
    int unkAC[4];                      // at 0xAC
    int mPinIndex;                     // at 0xBC, index in mPins
    int mTeeIndex;                     // at 0xC0, index in mTees
    int mPins[PIN_NUM];                // at 0xC4, or -1
    int mTeeNum[PIN_NUM];              // at 0x104
    int mTees[PIN_NUM][TEE_NUM];       // at 0x144
    int mTeeLevels[PIN_NUM][TEE_NUM];  // at 0x944
    int mCommonTee;                    // at 0x1144, tee of all pins, or -1
    //! Same pins and tees, sorted by level
    int mLevelTeeNum[LEVEL_NUM];        // at 0x1148
    int mLevelPins[LEVEL_NUM][TEE_NUM]; // at 0x1174
    int mLevelTees[LEVEL_NUM][TEE_NUM]; // at 0x16F4

    //! Whether the game hides its displays (see IsHideInfo)
    static bool sIsHideInfo;

    static RPGolConfig* spInstance;
};

//! @}

#endif
