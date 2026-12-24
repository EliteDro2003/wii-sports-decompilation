#ifndef RP_SPORTS_COMMON_PACK_TITLE_SCENE_H
#define RP_SPORTS_COMMON_PACK_TITLE_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLoadSaveDataScene.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsBuildTimeViewer;
class RPSportsLytTitle;
class RPSportsTitleBgCamera;
class RPSportsTitleBgModel;
class RPSysMessage;

// NOTE: Only the class name is official. The other names are guesses.

/**
 * @brief Sports Pack title screen scene
 */
class RPSportsPackTitleScene : public RPUtlLoadSaveDataScene {
public:
    virtual ~RPSportsPackTitleScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

    /**
     * @brief Changes to the main menu once the save data is ready
     */
    virtual void CalcReady(); // at 0xB4

    /**
     * @brief Accesses the current scene
     */
    static RPSportsPackTitleScene* instance() {
        return spInstance;
    }

    /**
     * @brief Accesses the messages in sports_message.bmg
     */
    RPSysMessage* GetSportsMessage() const {
        return mpSportsMessage;
    }

    /**
     * @brief Accesses the title layout
     */
    RPSportsLytTitle* GetLytTitle() const {
        return mpLytTitle;
    }

private:
    /**
     * @brief Scene state, after the states of the base class
     */
    enum EState {
        EState_WaitFade = 17, //!< Waiting for the scene to appear
        EState_BgAnm,         //!< Playing the background's intro
        EState_LytAnm,        //!< Playing the layout's intro
        EState_BatteryWindow, //!< Showing the low battery window
        EState_WaitButton,    //!< Waiting for the A and B buttons
        EState_End,           //!< Short delay before loading the save data
    };

    /**
     * @brief Reads one controller's battery level
     */
    class BatteryChecker {
    public:
        enum EState {
            EState_Request,    //!< Requesting the controller information
            EState_Wait,       //!< Waiting for the controller information
            EState_BatteryOk,  //!< Result: the battery level is fine
            EState_BatteryLow, //!< Result: the battery level is low
        };

    public:
        BatteryChecker() : mChannel(0), mState(0), mTimer(0) {}

        /**
         * @brief Updates the request
         *
         * @return Result, or the current state while there is none
         */
        s32 Calc() DECOMP_DONT_INLINE;

        void Reset() {
            mState = EState_Request;
            mTimer = 0;
        }

        void SetChannel(s32 channel) {
            mChannel = channel;
        }

    private:
        s32 mChannel; // at 0x0
        s32 mState;   // at 0x4
        s32 mTimer;   // at 0x8
    };

    //! Number of controllers to check
    static const int CHECKER_NUM = 4;

private:
    /**
     * @brief Checks the batteries and waits for the A and B buttons
     */
    void CalcWait();

    /**
     * @brief Fades from white after the boot scene, otherwise from black
     */
    inline void InitFadeColor();

    void ResetCheckers() {
        int i = CHECKER_NUM - 1;
        do {
            mCheckers[i].Reset();
        } while (--i >= 0);
    }

private:
    //! Battery checker of each controller
    BatteryChecker mCheckers[CHECKER_NUM]; // at 0x54
    //! common_message.bmg
    RPSysMessage* mpCommonMessage; // at 0x84
    //! sports_message.bmg
    RPSysMessage* mpSportsMessage; // at 0x88
    //! Background model
    RPSportsTitleBgModel* mpBgModel; // at 0x8C
    //! Background camera
    RPSportsTitleBgCamera* mpBgCamera; // at 0x90
    //! Title layout
    RPSportsLytTitle* mpLytTitle; // at 0x94
    //! Frames until the next battery check or the end of the scene
    s32 mTimer; // at 0x98
    //! Build time display
    RPSportsBuildTimeViewer* mpBuildTimeViewer; // at 0x9C

    //! Current scene
    static RPSportsPackTitleScene* spInstance;
};

//! @}

#endif
