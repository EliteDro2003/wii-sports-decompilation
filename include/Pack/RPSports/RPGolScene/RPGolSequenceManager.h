#ifndef RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#define RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolPhaseBase;
class RPGolSequenceDebug;
class RPGolSequenceNearpin;
class RPGolSequenceOnepat;
class RPGolSequenceStroke;
class RPGolSequenceTarget;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the sequence of every golf mode
 */
class RPGolSequenceManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolSequenceManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void Calc();

private:
    virtual ~RPGolSequenceManager(); // at 0x8

    RPGolSequenceManager();

    // NOTE: Only RPGolSequenceDebug has its own unit. The other class names
    // follow the strings of the mode names.
    RPGolSequenceDebug* mpDebug;     // at 0x4
    RPGolSequenceStroke* mpStroke;   // at 0x8
    RPGolSequenceOnepat* mpOnepat;   // at 0xC
    RPGolSequenceNearpin* mpNearpin; // at 0x10
    RPGolSequenceTarget* mpTarget;   // at 0x14
    RPGolPhaseBase* mpCurrent;       // at 0x18
    RPGolPhaseBase* mpNext;          // at 0x1C
    int mFrame;                      // at 0x20
    int mTimer;                      // at 0x24
    bool unk28;                      // at 0x28
    int mState;                      // at 0x2C

    static RPGolSequenceManager* spInstance;
};

//! @}

#endif
