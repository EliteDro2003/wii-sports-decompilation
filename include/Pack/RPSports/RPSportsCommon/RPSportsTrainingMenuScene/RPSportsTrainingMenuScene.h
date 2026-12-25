#ifndef RP_SPORTS_COMMON_TRAINING_MENU_SCENE_H
#define RP_SPORTS_COMMON_TRAINING_MENU_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

#include <egg/gfxe/eggScreen.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLogoModel;
class RPSportsLytMenuFrame;
class RPSportsLytTrainingExplain;
class RPSportsLytTrainingMenu;
class RPSportsMenuBgModel;
class RPSysLayout;
class RPSysLytResAccessor;

// NOTE: Only the class name is official. The member names are guesses.

/**
 * @brief Training menu of Wii Sports
 * @details The player chooses a game in RPSportsLytTrainingMenu. Then that
 * screen slides out to the left, and the explanation of the game
 * (RPSportsLytTrainingExplain) slides in from the right.
 */
class RPSportsTrainingMenuScene : public RPSysScene {
    friend class RPSportsResultSequence; // calls UnlockNextGame

public:
    enum EState {
        EState_WaitOpen,    //!< Short delay before UnlockNextGame (not used)
        EState_LoadOpen,    //!< Reading which games are open (not used)
        EState_Start,       //!< Showing the game select screen
        EState_Back,        //!< Returning to the main menu
        EState_Select,      //!< Choosing a game
        EState_SlideIn,     //!< Sliding to the explanation
        EState_SlideOut,    //!< Sliding back to the game select screen
        EState_Explain,     //!< Showing the explanation
        EState_ChangeScene, //!< Starting the chosen game
    };

public:
    static RPSportsTrainingMenuScene* GetInstance() {
        return spInstance;
    }

    virtual ~RPSportsTrainingMenuScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

    static EGG::Screen::TVMode GetTVMode() DECOMP_DONT_INLINE;

private:
    static void UnlockNextGame(bool);

    void CalcSlideIn();
    void CalcSlideOut();
    void CalcState();

private:
    static RPSportsTrainingMenuScene* spInstance;

    int mUnk44; // at 0x44, set to 0 but never read
    int mUnk48; // at 0x48, set to 0 but never read
    int mState; // at 0x4C, see EState
    //! Width of the screen in pixels
    int mWidth; // at 0x50
    //! Frames that remain in the state. The state ends when it is below 0
    int mTimer; // at 0x54
    //! Screen of the layout view
    RPGrpScreen* mpScreen; // at 0x58
    //! Not used
    RPSysLytResAccessor* mpResAccessor; // at 0x5C
    //! Menu frame layout
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x60
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x64
    //! Game explanation layout
    RPSportsLytTrainingExplain* mpExplain; // at 0x68
    //! Game select layout
    RPSportsLytTrainingMenu* mpMenu; // at 0x6C
    //! Wii Sports logo model
    RPSportsLogoModel* mpLogoModel; // at 0x70
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x74
};

//! @}

#endif
