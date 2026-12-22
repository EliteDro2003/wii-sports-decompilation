#ifndef RP_SPORTS_TNS_MAIN_H
#define RP_SPORTS_TNS_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysMessage;
class RPTnsBallManager;
class RPTnsConfig;
class RPTnsDrawManager;
class RPTnsLayoutManager;
class RPTnsObjManager;
class RPTnsPlayerManager;
class RPTnsReplay;
class RPTnsSequenceManager;
class RPTnsSystemSound;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of every tennis manager
 */
class RPTnsMain : public RP_DEBUG_STUB_2 {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPTnsMain* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Creates the managers
     */
    void Configure();
    /**
     * @brief Loads the archives of the court
     */
    void LoadArchive();
    void LoadResource();
    void Reset();

    /**
     * @brief Updates the scene once per frame, before the ball steps
     */
    void PreCalc();
    /**
     * @brief Updates the scene for one ball step (four per frame)
     */
    void SubCalc();
    /**
     * @brief Updates the scene once per frame, after the ball steps
     */
    void Calc();
    /**
     * @brief Updates the models and the cameras (also while paused)
     */
    void CalcView();

    void UserDraw();
    void PauseCallBack(bool enter);

    BOOL IsPause() const {
        return mIsPause;
    }
    void SetPause(BOOL pause) {
        mIsPause = pause;
    }

    RPTnsDrawManager* GetDrawManager() const {
        return mpDrawManager;
    }
    RPTnsPlayerManager* GetPlayerManager() const {
        return mpPlayerManager;
    }
    RPTnsBallManager* GetBallManager() const {
        return mpBallManager;
    }
    RPTnsConfig* GetConfig() const {
        return mpConfig;
    }
    RPTnsSequenceManager* GetSequenceManager() const {
        return mpSequenceManager;
    }
    RPTnsObjManager* GetObjManager() const {
        return mpObjManager;
    }
    RPTnsReplay* GetReplay() const {
        return mpReplay;
    }
    RPTnsLayoutManager* GetLayoutManager() const {
        return mpLayoutManager;
    }
    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
    RPTnsSystemSound* GetSystemSound() const {
        return static_cast<RPTnsSystemSound*>(mpSoundObject);
    }

private:
    RPTnsMain() : mIsPause(FALSE) {}
    virtual ~RPTnsMain(); // at 0x8

public:
    f32 unk4;      // at 0x4
    int mStopTime; // at 0x8, frames left before the next step
    int unkC;      // at 0xC, frames to put in mStopTime
    BOOL mIsPause; // at 0x10

private:
    RPTnsDrawManager* mpDrawManager;         // at 0x14
    RPTnsPlayerManager* mpPlayerManager;     // at 0x18
    RPTnsBallManager* mpBallManager;         // at 0x1C
    RPTnsConfig* mpConfig;                   // at 0x20
    RPTnsSequenceManager* mpSequenceManager; // at 0x24
    RPTnsObjManager* mpObjManager;           // at 0x28
    RPTnsReplay* mpReplay;                   // at 0x2C
    RPTnsLayoutManager* mpLayoutManager;     // at 0x30
    RPSysMessage* mpMessage;                 // at 0x34
    void* mpFxSetter;    // at 0x38, derives from RPSportsFxSetter
    void* mpSoundObject; // at 0x3C, sound object with six handles

    static RPTnsMain* spInstance;
};

//! @}

#endif
