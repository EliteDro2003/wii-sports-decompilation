#ifndef RP_SPORTS_TNS_MAIN_H
#define RP_SPORTS_TNS_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSportsFxSetter;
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
 *
 * @details RPTnsScene creates it and calls it. Without a pause, one frame is
 * PreCalc, four times SubCalc, Calc and CalcView. In a pause it is only
 * CalcView.
 */
class RPTnsMain : public RP_DEBUG_STUB_2 {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPTnsMain* GetInstance() {
        return spInstance;
    }

    void Configure();
    void LoadArchive();
    void LoadResource();
    void Reset();

    void PreCalc();
    void SubCalc();
    void Calc();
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
        return mpSystemSound;
    }

private:
    RPTnsMain() : mIsPause(FALSE) {}
    virtual ~RPTnsMain(); // at 0x8

public:
    //! Time that passes in one ball step. The ball velocity is the distance per
    //! unit of this time
    f32 mStepTime; // at 0x4
    int mStopTime; // at 0x8, frames that the court still stands still
    //! Number of frames to stop the court from the next PreCalc on. The game
    //! only ever writes 0, so the court never stops this way
    int mNextStopTime; // at 0xC
    BOOL mIsPause;     // at 0x10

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
    RPSportsFxSetter* mpFxSetter;            // at 0x38
    RPTnsSystemSound* mpSystemSound;         // at 0x3C

    static RPTnsMain* spInstance;
};

//! @}

#endif
