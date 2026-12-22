#ifndef RP_SPORTS_GOL_CONFIG_H
#define RP_SPORTS_GOL_CONFIG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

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

    void LoadResource();
    void Reset();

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

    int mScores[HOLE_NUM][PLAYER_NUM]; // at 0x4
    int mMode;                         // at 0x94
    int mHole;                         // at 0x98
    bool unk9C;                        // at 0x9C
    bool unk9D;                        // at 0x9D
    int unkA0;                         // at 0xA0
    int unkA4;                         // at 0xA4
    int unkA8;                         // at 0xA8
    int unkAC[4];                      // at 0xAC
    int mWindTableIndex;               // at 0xBC, index in unkC4
    int mWindTableSubIndex;            // at 0xC0, index in unk144
    int unkC4[16];                     // at 0xC4
    int unk104[16];                    // at 0x104, entries used in unk144
    int unk144[16][32];                // at 0x144
    int unk944[16][32];                // at 0x944
    int unk1144;                       // at 0x1144
    int unk1148[11];                   // at 0x1148, entries used in unk1174
    int unk1174[11][32];               // at 0x1174
    int unk16F4[11][32];               // at 0x16F4

    static bool sDebugMode; // guess

    static RPGolConfig* spInstance;
};

//! @}

#endif
