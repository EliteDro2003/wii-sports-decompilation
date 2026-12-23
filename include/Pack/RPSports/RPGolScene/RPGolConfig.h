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
 * @brief Rules, course and scores of the current game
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
        EMode_1 = 1,
        EMode_2,                // Default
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

    /**
     * @brief Gets the wind of the current hole
     *
     * @param[out] pDir Direction (0-7, 8 without wind)
     * @param[out] pSpeed Speed (0-15, 16 without wind)
     */
    void GetWind(int* pDir, int* pSpeed);

    /**
     * @brief Saves the scores and goes to the next hole
     *
     * @return Whether there is a next hole
     */
    BOOL NextHole();

    /**
     * @name Pins and tees of the course
     * @details A course can have several pins. Every pin has its own tees. The
     * training modes sort the tees into levels.
     */
    /**@{*/
    /**
     * @brief Selects a random pin (of the first three)
     */
    void SelectRandomPin();
    /**
     * @brief Selects a pin and a tee by their numbers in the course data
     */
    void SelectPinTee(int pin, int tee);
    /**
     * @brief Gets a random pin and tee of a level
     */
    void GetRandomPinTee(int level, int* pPin, int* pTee);
    /**
     * @brief Registers a tee
     *
     * @param idx Pin index
     * @param tee Number of the tee in the course data
     * @param level Level, or zero to use the tee for every pin
     * @param single Whether to use the tee for this pin only
     */
    void AddTee(int idx, int tee, int level, BOOL single);
    /**
     * @brief Registers a pin
     *
     * @param idx Pin index
     * @param pin Number of the pin in the course data
     */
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
    // NOTE: Names are guesses (RPGolFieldManager)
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
    // NOTE: Name is a guess. The meaning of the values is not known.
    int GetUnkAC(int i) const {
        return unkAC[i];
    }

    /**
     * @brief Always true. The field manager tests it before it makes shadows
     */
    static BOOL fn_8029D970();

    /**
     * @brief Tests whether the mode is one of the training or fitness events
     */
    static BOOL IsTraining();
    /**
     * @brief Gets the name of the course archive
     */
    static const char* GetCourseName();
    /**
     * @brief Gets the par of a hole
     */
    static int GetPar(int hole);
    /**
     * @brief Gets the par of the current hole
     */
    static int GetCurrentPar();
    /**
     * @brief Gets the number of the current hole (from 1)
     */
    static int GetHoleNo();
    /**
     * @brief Gets the number of holes in the mode
     */
    static int GetHoleNum();

    /**
     * @brief Gets the hole at an index in the mode
     */
    static int GetHole(int idx);
    /**
     * @brief Gets the index of the current hole in the mode
     */
    static int GetHoleIndex();
    /**
     * @brief Tests whether the current hole is the first one of the mode
     */
    static BOOL IsFirstHole();

    /**
     * @brief Gets the strokes of a player on a hole
     *
     * @param idx Index of the hole in the mode
     */
    static int GetScore(int idx, int player);
    /**
     * @brief Gets the strokes of a player on a hole, relative to par
     *
     * @param idx Index of the hole in the mode
     */
    static int GetParScore(int idx, int player);
    /**
     * @brief Gets the strokes of a player so far, relative to par
     *
     * @param current Whether to add the current hole
     */
    static int GetTotalParScore(int player, BOOL current);

    /**
     * @name Course map
     */
    /**@{*/
    /**
     * @brief Moves a position to the center of the map of the current hole
     */
    static void OffsetMapPos(RPGolVec3* pPos);
    /**
     * @brief Turns the angle of the map of the current hole
     */
    static void OffsetMapAngle(f32* pAngle);
    /**
     * @brief Gets the position that the map camera of the current hole uses as
     * its target (the pin, if the hole has no own position)
     */
    static const RPGolVec3& GetMapTarget();
    /**@}*/

    /**
     * @name Field type of the current hole
     */
    /**@{*/
    static BOOL IsFieldType1();
    static BOOL IsFieldType2();
    static BOOL IsFieldType3();
    /**@}*/

    /**
     * @brief Tests whether sDebugMode is set
     */
    static bool IsDebugMode();

private:
    virtual ~RPGolConfig(); // at 0x8

    RPGolConfig();

    enum { HOLE_NONE = 15 };

    //! @brief Gets the first hole of the mode
    static int GetFirstHole();
    static int FindHole(const char* pName);

    void Setup();
    void SetupStroke();
    void SetupTraining();
    void SetupPhysical();
    void SetupWind();
    void SaveScore();
    void LoadScore(const RPSportsStaticMem* pStaticMem);

    int mScores[HOLE_NUM][PLAYER_NUM]; // at 0x4
    int mMode;                         // at 0x94
    int mHole;                         // at 0x98
    bool unk9C;                        // at 0x9C
    bool unk9D;                        // at 0x9D
    int unkA0;                         // at 0xA0
    int unkA4;                         // at 0xA4
    int unkA8;                         // at 0xA8
    int unkAC[4];                      // at 0xAC
    int mPinIndex;                     // at 0xBC
    int mTeeIndex;                     // at 0xC0, index in mTees
    int mPins[PIN_NUM];                // at 0xC4, or -1
    int mTeeNum[PIN_NUM];              // at 0x104
    int mTees[PIN_NUM][TEE_NUM];       // at 0x144
    int mTeeLevels[PIN_NUM][TEE_NUM];  // at 0x944
    int mCommonTee;                    // at 0x1144
    int mLevelTeeNum[LEVEL_NUM];       // at 0x1148
    int mLevelPins[LEVEL_NUM][TEE_NUM]; // at 0x1174
    int mLevelTees[LEVEL_NUM][TEE_NUM]; // at 0x16F4

    static bool sDebugMode; // guess

    static RPGolConfig* spInstance;
};

//! @}

#endif
