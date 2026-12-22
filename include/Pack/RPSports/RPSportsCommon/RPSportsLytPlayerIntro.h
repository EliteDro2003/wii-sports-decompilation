#ifndef RP_SPORTS_COMMON_LYT_PLAYER_INTRO_H
#define RP_SPORTS_COMMON_LYT_PLAYER_INTRO_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysEffect;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Player introduction before a training game (playerIntroduction)
 * @details Shows the current player's name, best record and medal.
 */
class RPSportsLytPlayerIntro {
public:
    /**
     * @brief Constructor
     */
    RPSportsLytPlayerIntro();

    /**
     * @brief Loads the layout
     *
     * @param pArchive Archive that holds playerIntroduction.arc
     * @param pMessage Message resource
     */
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage);
    /**
     * @brief Resets the layout state
     */
    void Reset();
    /**
     * @brief Updates the introduction
     */
    void Calc();
    /**
     * @brief Draws the introduction
     */
    void Draw();

    /**
     * @brief Starts the introduction of the current player
     */
    void Open();
    /**
     * @brief Tests whether the out animation has started
     */
    bool IsClosing() const;
    /**
     * @brief Tests whether the introduction has ended
     */
    bool IsClosed() const;

private:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_None,  //!< Hidden
        EState_Open,  //!< Starting the in animation
        EState_In,    //!< Playing the in animation
        EState_Wait,  //!< Waiting for the player
        EState_Out,   //!< Playing the out animation
        EState_Close, //!< Finished
    };

    enum EAnm {
        EAnm_In,
        EAnm_Out,
        EAnm_2, // Unused
        EAnm_LedOn,
        EAnm_LedOff,
        EAnm_Max
    };

    enum EPane {
        EPane_0, // Unused
        EPane_Led1,
        EPane_Led2,
        EPane_Led3,
        EPane_Led4,
        EPane_Medal,
        EPane_MedalCopper,
        EPane_MedalSilver,
        EPane_MedalGold,
        EPane_MedalPlatinum,
        EPane_Strap,
        EPane_11, // Unused
        EPane_12, // Unused
        EPane_Max
    };

    //! Number of platinum medal effects
    static const int EFFECT_MAX = 3;

    void StartAnm(int id);
    void OpenButton();
    void UpdateColor();
    void UpdateName();
    void UpdateStrap();
    void UpdateRecord();
    void UpdateEffect();
    void UpdateLed();
    void UpdateMedal();

private:
    RPSysMessage* mpMessage;            // at 0x0
    RPSysLayout* mpLayout;              // at 0x4
    RPSysLytAnmObj* mpAnms[EAnm_Max];   // at 0x8
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x1C
    RPSysEffect* mpEffects[EFFECT_MAX]; // at 0x50
    int mState;                         // at 0x5C
    f32 mTimer;                         // at 0x60
    bool mIsVisible;                    // at 0x64
    bool mIsSePlayed;                   // at 0x65
};

//! @}

#endif
