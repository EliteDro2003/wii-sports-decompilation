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
 * @details The background and the logo move in, then the prompt for the A and B
 * buttons. After the player has held both, the base class checks and loads the
 * save data (EState values below EState_WaitFade), and the scene changes to the
 * main menu.
 *
 * While the prompt waits, the scene also checks the batteries of the Wii
 * Remotes and opens a window when one of them is low.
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
        EState_BgAnm,         //!< The background and the logo appear
        EState_LytAnm,        //!< The prompt for the buttons appears
        EState_BatteryWindow, //!< Showing the low battery window
        EState_WaitButton,    //!< Waiting for the A and B buttons
        EState_End,           //!< Short delay, then the base class goes on
    };

    /**
     * @brief Reads the battery level of one controller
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
        BatteryChecker() : mControllerNo(0), mState(0), mTimer(0) {}

        s32 Calc() DECOMP_DONT_INLINE;

        void Reset() {
            mState = EState_Request;
            mTimer = 0;
        }

        void SetControllerNo(s32 controllerNo) {
            mControllerNo = controllerNo;
        }

    private:
        //! Index of the controller
        s32 mControllerNo; // at 0x0
        //! EState_Request or EState_Wait. The results are only returned
        s32 mState; // at 0x4
        //! Time since the request (frames)
        s32 mTimer; // at 0x8
    };

    //! Number of controllers to check
    static const int CHECKER_NUM = 4;

private:
    void CalcWait();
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
    //! Frames until the batteries are checked (EState_WaitButton), or until the
    //! save data is loaded (EState_End)
    s32 mTimer; // at 0x98
    //! Build time display
    RPSportsBuildTimeViewer* mpBuildTimeViewer; // at 0x9C

    //! Current scene
    static RPSportsPackTitleScene* spInstance;
};

//! @}

#endif
